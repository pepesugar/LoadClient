"""Агент документации LoadDistributor на OpenCode Console (Go).

Рендерер промптов — generate_prompts.py из библиотеки шаблонов
(docs_prompts/), подключается на месте через sys.path: библиотека —
источник истины и о том, ЧТО рендерить (templates/, registry.yaml,
SYSTEM.md), и о том, КАК рендерить. Этот пакет — транспорт до модели
и оркестрация пользовательского потока.
"""

import importlib
import os
import sys
import uuid
from pathlib import Path

import yaml
from dotenv import load_dotenv
from openai import OpenAI

# Модель из списка тарифа Go (https://opencode.ai/console/go).
# Дешёвая и с большим лимитом запросов в окне 5 часов — для проверки связи.
DEFAULT_MODEL = "qwen3.8-flash"

# OpenAI-совместимый эндпоинт ПОДПИСКИ Go.
# Важно: без "/go/" в пути запросы ушли бы на pay-as-you-go
# и оплачивались с кредитного баланса вместо подписки.
GO_BASE_URL = "https://opencode.ai/inference/go/openai/v1"


def _library_root() -> Path:
    """Находит корень библиотеки шаблонов (каталог с registry.yaml).

    Восходим от каталога этого файла вверх по дереву, а не используем
    жёсткий индекс родителей — так пакет не сломается при переносе.
    От этого каталога же ищем generate_prompts.py и templates/.
    """
    current = Path(__file__).resolve().parent
    for candidate in current.parents:
        if (candidate / "registry.yaml").exists():
            return candidate
    raise FileNotFoundError(
        "Не найден registry.yaml: пакет должен лежать внутри библиотеки "
        "шаблонов (docs_prompts/autoscript)."
    )


def _load_generator():
    """Подключает generate_prompts.py из библиотеки как модуль.

    Используется sys.path-трюк: генератор лежит вне uv-пакета и его
    нельзя импортировать иначе. Хак осознанно принят как часть дизайна:
    рендерер живёт в библиотеке и используется "на месте", чтобы не
    плодить вторую копию логики. Имя модуля generate_prompts уникально,
    конфликтов импорта не ожидается. Сам файл защищён
    `if __name__ == "__main__"`, поэтому импорт ничего не выполняет.
    """
    root = _library_root()
    if not (root / "generate_prompts.py").exists():
        raise FileNotFoundError(
            f"generate_prompts.py не найден в {root} — рендерер — часть "
            "библиотеки, без него агент не работает."
        )
    sys.path.insert(0, str(root))
    return importlib.import_module("generate_prompts")


def load_system_prompt() -> str:
    """Читает системный промпт из SYSTEM.md рядом с registry.yaml.

    SYSTEM.md — часть библиотеки, а не секрет, поэтому читаем напрямую
    (в отличие от .env, который трогает только load_dotenv).
    """
    path = _library_root() / "SYSTEM.md"
    if not path.exists():
        raise FileNotFoundError(
            f"SYSTEM.md не найден в {path} — зарегистрируйте его в registry.yaml."
        )
    return path.read_text(encoding="utf-8")


def make_client() -> OpenAI:
    """Собирает клиент OpenAI под подписку OpenCode Go.

    Кроссплатформенный автоподхват ключа:
    load_dotenv() ищет .env, поднимаясь от текущего каталога вверх,
    и вливает переменные в os.environ. Работает одинаково на
    Windows/Linux/macOS и не зависит от версии uv.
    По умолчанию уже существующие переменные окружения НЕ
    перезаписываются — приоритет у реального окружения, а не у файла.
    """
    load_dotenv()

    key = os.environ.get("OPENCODE_API_KEY")
    if not key:
        raise RuntimeError(
            "OPENCODE_API_KEY не задан. Положите ключ в файл .env "
            "в корне проекта (docs_prompts/autoscript) в формате:\n"
            "  OPENCODE_API_KEY=oc_sk_..."
        )

    return OpenAI(
        api_key=key,
        base_url=GO_BASE_URL,
        default_headers={
            # Go ТРЕБУЕТ session ID в каждом запросе: без него подписка
            # не применяется. ID должен быть стабильным в рамках одного
            # диалога/процесса — здесь он создаётся один раз на процесс.
            "x-opencode-session": f"ses_{uuid.uuid4()}"
        },
    )


def render_prompt(gen, root: Path) -> str | None:
    """Диалог выбора шаблона и параметров через примитивы генератора.

    Логика рендеринга не копируется: menu/ввод/подстановка вызываются
    из generate_prompts.py. Возвращает готовый текст промпта или None,
    если пользователь вышел (Q).
    """
    paths = sorted((root / "templates").glob("*.yaml"))
    if not paths:
        raise FileNotFoundError(f"В {root / 'templates'} нет YAML-шаблонов.")
    path = gen.choose_template(paths)
    if path is None:
        return None
    template = gen.load_yaml(path)
    return gen.render(template, gen.collect_values(template))


def maybe_save(prompt_text: str) -> None:
    """Опциональная запись промпта в файл (наследие команды W генератора).

    Готовый промпт в любом случае уйдёт модели — это рабочий документ
    агента; запись нужна, чтобы оставить артефакт в ../docs.
    """
    action = input("\nW — записать в файл, Enter — отправить модели: ").strip().lower()
    if action != "w":
        return
    destination = Path(input("Путь к выходному файлу: ").strip()).expanduser()
    destination.parent.mkdir(parents=True, exist_ok=True)
    destination.write_text(prompt_text, encoding="utf-8")
    print(f"Записано: {destination}")


def main() -> int:
    """Поток: рендер промпта из шаблона -> показ -> отправка модели -> ответ."""
    gen = _load_generator()
    client = make_client()
    system_prompt = load_system_prompt()

    prompt_text = render_prompt(gen, _library_root())
    if prompt_text is None:  # пользователь выбрал Q в меню шаблонов
        return 0

    print("\n" + prompt_text)
    maybe_save(prompt_text)

    resp = client.chat.completions.create(
        model=DEFAULT_MODEL,
        messages=[
            # Системное сообщение задаёт роль и правила агента (SYSTEM.md);
            # отрендеренный шаблон — задача пользователя.
            {"role": "system", "content": system_prompt},
            {"role": "user", "content": prompt_text},
        ],
    )
    print("\n--- Ответ модели ---")
    print(resp.choices[0].message.content)
    return 0


if __name__ == "__main__":
    try:
        raise SystemExit(main())
    # Тот же набор исключений, что у генератора: падение рендера даёт
    # одну строку диагностики вместо стектрейса.
    except (OSError, ValueError, KeyError, yaml.YAMLError) as error:
        print(f"Ошибка: {error}", file=sys.stderr)
        raise SystemExit(1) from error

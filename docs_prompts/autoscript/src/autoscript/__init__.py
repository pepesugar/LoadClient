"""Агент документации LoadDistributor на OpenCode Console.

Провайдер и ключ: из .env, при отсутствии — интерактивный ввод.
Модель выбирается пользователем перед отправкой промпта.
"""

import getpass
import importlib
import os
import sys
import uuid
from pathlib import Path

import yaml
from dotenv import load_dotenv
from openai import OpenAI

# --- Конфигурация провайдеров ---
# Провайдер -> base URL. Подписка Go требует "/go/" в пути
# и заголовок x-opencode-session; pay-as-you-go — обычный путь
# и оплата с кредитного баланса.
PROVIDER_BASE_URLS = {
    "go": "https://opencode.ai/inference/go/openai/v1",
    "payg": "https://opencode.ai/inference/openai/v1",
}

# Дефолты, если в .env ничего не указано и пользователь не ввёл сам.
DEFAULT_PROVIDER = "go"
DEFAULT_MODEL = "qwen3.8-flash"


def _library_root() -> Path:
    """Находит корень библиотеки шаблонов (каталог с registry.yaml).

    Восходим от каталога этого файла вверх по дереву, а не используем
    жёсткий индекс родителей — так пакет не сломается при переносе.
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

    sys.path-трюк осознан: рендерер — часть библиотеки и используется
    "на месте", без копирования логики. Имя модуля уникально, файл
    защищён `if __name__ == "__main__"`, импорт ничего не выполняет.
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


def ensure_credentials() -> tuple[str, str]:
    """Возвращает (ключ, провайдер), досыпая недостающее из ввода.

    Приоритет: переменные окружения (.env) -> интерактивный ввод.
    Введённые значения сохраняются в os.environ до конца запуска.
    Ключ запрашивается через getpass — не отображается на экране
    и не остаётся в истории консоли.
    """
    load_dotenv()

    key = os.environ.get("OPENCODE_API_KEY", "").strip()
    if not key:
        key = getpass.getpass("OpenCode API key (ввод скрыт): ").strip()
        if not key:
            raise RuntimeError("Ключ не введён — работа прервана.")
        os.environ["OPENCODE_API_KEY"] = key

    provider = os.environ.get("OPENCODE_PROVIDER", "").strip()
    if not provider:
        print("Провайдер ключа:")
        for index, name in enumerate(sorted(PROVIDER_BASE_URLS), start=1):
            print(f"  {index}. {name}")
        answer = input("Номер или имя провайдера [1]: ").strip().lower()
        names = sorted(PROVIDER_BASE_URLS)
        if answer.isdigit() and 1 <= int(answer) <= len(names):
            provider = names[int(answer) - 1]
        elif answer in PROVIDER_BASE_URLS:
            provider = answer
        else:
            provider = names[0]  # пустой/неверный ввод -> первый в меню
        os.environ["OPENCODE_PROVIDER"] = provider

    return key, provider


def make_client(api_key: str, provider: str) -> OpenAI:
    """Собирает клиент под выбранный провайдер.

    Провайдер валидируется по PROVIDER_BASE_URLS: в клиент может
    попасть только адрес из внутреннего словаря — ключ не утечёт
    в посторонний URL из-за опечатки в .env.
    """
    base_url = PROVIDER_BASE_URLS.get(provider)
    if base_url is None:
        raise ValueError(
            f"Неизвестный провайдер: {provider!r}. "
            f"Доступны: {', '.join(sorted(PROVIDER_BASE_URLS))}."
        )

    return OpenAI(
        api_key=api_key,
        base_url=base_url,
        default_headers={
            # Обязателен только для Go; для pay-as-you-go безвреден.
            # Стабильный ID на процесс для переиспользования prompt cache.
            "x-opencode-session": f"ses_{uuid.uuid4()}"
        },
    )


def choose_model(client: OpenAI) -> str:
    """Выбор модели перед отправкой: серверный список или ввод руками.

    Меню строится из живого списка endpoint'а (/models). Если сервер
    недоступен или эндпоинт не отвечает, деградируем до ручного ввода
    и дефолта, а не роняем сессию.
    """
    model_ids: list[str] = []
    try:
        for item in client.models.list():
            model_ids.append(item.id)
    except Exception as error:  # noqa: BLE001 — любая сетевая ошибка не фатальна
        print(f"Список моделей недоступен ({error.__class__.__name__}).")

    print("\nМодель для отправки:")
    if model_ids:
        for index, name in enumerate(model_ids, start=1):
            print(f"  {index}. {name}")
    print(f"  Enter — по умолчанию ({DEFAULT_MODEL}); m — ввести id вручную")

    answer = input("Номер модели или m: ").strip().lower()
    if answer == "m":
        manual = input("Идентификатор модели: ").strip()
        if manual:
            return manual
        return DEFAULT_MODEL
    if answer.isdigit() and model_ids and 1 <= int(answer) <= len(model_ids):
        return model_ids[int(answer) - 1]
    return DEFAULT_MODEL


def render_prompt(gen, root: Path) -> str | None:
    """Диалог выбора шаблона и параметров через примитивы генератора.

    Логика рендеринга не копируется: menu/ввод/подстановка вызываются
    из generate_prompts.py. Возвращает текст промпта или None (Q).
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

    Готовый промпт в любом случае уйдёт модели; запись — артефакт в ../docs.
    """
    action = input("\nW — записать в файл, Enter — выбрать модель: ").strip().lower()
    if action != "w":
        return
    destination = Path(input("Путь к выходному файлу: ").strip()).expanduser()
    destination.parent.mkdir(parents=True, exist_ok=True)
    destination.write_text(prompt_text, encoding="utf-8")
    print(f"Записано: {destination}")


def main() -> int:
    """Рендер промпта -> выбор модели -> отправка -> ответ -> выход."""
    gen = _load_generator()
    api_key, provider = ensure_credentials()
    client = make_client(api_key, provider)
    system_prompt = load_system_prompt()

    prompt_text = render_prompt(gen, _library_root())
    if prompt_text is None:  # пользователь выбрал Q в меню шаблонов
        return 0

    print("\n" + prompt_text)
    maybe_save(prompt_text)

    model = choose_model(client)

    resp = client.chat.completions.create(
        model=model,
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
    # Тот же набор исключений, что у генератора: падение даёт
    # одну строку диагностики вместо стектрейса.
    except (OSError, ValueError, KeyError, yaml.YAMLError) as error:
        print(f"Ошибка: {error}", file=sys.stderr)
        raise SystemExit(1) from error

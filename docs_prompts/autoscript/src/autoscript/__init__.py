"""Агент документации LoadDistributor на OpenCode Console (Go).

Системный промпт агента живёт в библиотеке шаблонов:
docs_prompts/SYSTEM.md, зарегистрирован в docs_prompts/registry.yaml
(раздел system_prompts). Библиотека — источник истины о том, КАК
агент документирует проект; этот пакет — транспорт до модели.
"""

import os
import uuid
from pathlib import Path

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
    """
    current = Path(__file__).resolve().parent
    for candidate in current.parents:
        if (candidate / "registry.yaml").exists():
            return candidate
    raise FileNotFoundError(
        "Не найден registry.yaml: пакет должен лежать внутри библиотеки "
        "шаблонов (docs_prompts/autoscript)."
    )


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


def main() -> None:
    """Дым-тест агента: системный промпт из библиотеки + вопрос по реестру."""
    client = make_client()

    resp = client.chat.completions.create(
        model=DEFAULT_MODEL,
        messages=[
            # Системное сообщение задаёт роль и правила агента (SYSTEM.md);
            # задачи пользователя идут отдельными сообщениями роли user.
            {"role": "system", "content": load_system_prompt()},
            {
                "role": "user",
                "content": (
                    "Какой шаблон из реестра подойдёт, чтобы задокументировать "
                    "новый метод DbConnector, и какие параметры для него "
                    "обязательны?"
                ),
            },
        ],
    )
    print(resp.choices[0].message.content)


if __name__ == "__main__":
    main()

"""Проверка доступа к OpenCode Console (Go) через OpenAI-совместимый API."""

import os
import uuid

from dotenv import load_dotenv
from openai import OpenAI

# Модель из списка тарифа Go (https://opencode.ai/console/go).
# Дешёвая и с большим лимитом запросов в окне 5 часов — для проверки связи.
DEFAULT_MODEL = "qwen3.8-flash"

# OpenAI-совместимый эндпоинт ПОДПИСКИ Go.
# Важно: без "/go/" в пути запросы ушли бы на pay-as-you-go
# и оплачивались с кредитного баланса вместо подписки.
GO_BASE_URL = "https://opencode.ai/inference/go/openai/v1"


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
    """Дым-тест: одна минимальная фраза через подписку Go."""
    client = make_client()

    resp = client.chat.completions.create(
        model=DEFAULT_MODEL,
        messages=[{"role": "user", "content": "Привет!"}],
    )
    print(resp.choices[0].message.content)


if __name__ == "__main__":
    main()

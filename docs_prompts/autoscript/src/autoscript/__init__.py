from openai import OpenAI
import os

client = OpenAI(
    base_url="https://opencode.ai/inference/go/v1",
    api_key=os.environ["KEY"],  # oc_sk_…
)

res = client.chat.completions.create(
    model="qwen3.8-flash",
    messages=[{"role": "user", "content": "Say hi"}],
)

def main() -> None:
    print("Hello from autoscript!")

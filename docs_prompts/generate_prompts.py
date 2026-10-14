"""Interactive YAML prompt renderer for the LoadDistributor documentation library."""

from __future__ import annotations

import argparse
import re
import sys
from pathlib import Path
from typing import Any

import yaml

PLACEHOLDER = re.compile(r"\{\{\s*([A-Za-z_][A-Za-z0-9_]*)\s*\}\}")


def load_yaml(path: Path) -> dict[str, Any]:
    with path.open("r", encoding="utf-8") as stream:
        value = yaml.safe_load(stream)
    if not isinstance(value, dict):
        raise ValueError(f"{path} must contain a YAML mapping")
    return value


def render(template: dict[str, Any], values: dict[str, Any]) -> str:
    text = template["template"]
    effective_values = dict(values)
    for item in template.get("variables", []):
        if item["name"] not in effective_values and "default" in item:
            effective_values[item["name"]] = item["default"]
    variables = {item["name"] for item in template.get("variables", [])}
    unknown = set(effective_values) - variables
    if unknown:
        raise ValueError(f"Unknown variables: {', '.join(sorted(unknown))}")
    missing = [
        item["name"]
        for item in template.get("variables", [])
        if item.get("required", False)
        and not str(effective_values.get(item["name"], "")).strip()
    ]
    if missing:
        raise ValueError(f"Required variables are missing: {', '.join(missing)}")
    return PLACEHOLDER.sub(
        lambda match: str(effective_values.get(match.group(1), match.group(0))), text
    )


def collect_values(template: dict[str, Any]) -> dict[str, str]:
    values: dict[str, str] = {}
    for item in template.get("variables", []):
        default = item.get("default")
        suffix = f" [{default}]" if default is not None else ""
        answer = input(f"{item['description']}{suffix}: ").strip()
        if not answer and default is not None:
            answer = str(default)
        if item.get("required", False) and not answer:
            raise ValueError(f"Required value not provided: {item['name']}")
        values[item["name"]] = answer
    return values


def choose_template(paths: list[Path]) -> Path | None:
    print("Доступные шаблоны:")
    for index, path in enumerate(paths, start=1):
        template = load_yaml(path)
        print(f"{index}. {template.get('title', path.stem)} ({template.get('id', path.stem)})")
    answer = input("Выберите номер шаблона (Q — выход): ").strip()
    if answer.lower() == "q":
        return None
    try:
        selected = int(answer) - 1
    except ValueError as error:
        raise ValueError("Ожидался номер шаблона или Q") from error
    if selected < 0 or selected >= len(paths):
        raise ValueError("Номер шаблона вне диапазона")
    return paths[selected]


def interactive(template_dir: Path) -> int:
    paths = sorted(template_dir.glob("*.yaml"))
    if not paths:
        raise FileNotFoundError(f"No YAML templates found in {template_dir}")
    path = choose_template(paths)
    if path is None:
        return 0
    template = load_yaml(path)
    result = render(template, collect_values(template))
    print("\n" + result)
    while True:
        action = input("\nW — записать в файл, Q — закрыть: ").strip().lower()
        if action == "q":
            return 0
        if action == "w":
            destination = Path(input("Путь к выходному файлу: ").strip()).expanduser()
            destination.parent.mkdir(parents=True, exist_ok=True)
            destination.write_text(result, encoding="utf-8")
            print(f"Записано: {destination}")
            return 0
        print("Введите W или Q.")


def check_cases(template_dir: Path, test_dir: Path) -> int:
    cases = sorted(test_dir.glob("*.yaml"))
    if not cases:
        raise FileNotFoundError(f"No YAML test cases found in {test_dir}")
    for case_path in cases:
        case = load_yaml(case_path)
        template = load_yaml(template_dir / f"{case['template']}.yaml")
        values = {**case.get("required_values", {}), **case.get("optional_values", {})}
        result = render(template, values)
        if PLACEHOLDER.search(result):
            raise ValueError(f"Unresolved placeholder in {case_path}")
        for fragment in case.get("assert", {}).get("contains", []):
            if fragment not in result:
                raise ValueError(f"Missing expected text in {case_path}: {fragment}")
    print(f"Passed {len(cases)} YAML test cases.")
    return 0


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    root = Path(__file__).resolve().parent
    default_dir = root.parent / "docs"
    parser.add_argument("--templates-dir", type=Path, default=default_dir)
    parser.add_argument("--check", action="store_true", help="run YAML test cases")
    parser.add_argument("--tests-dir", type=Path, default=root / "tests")
    args = parser.parse_args()
    try:
        if args.check:
            return check_cases(args.templates_dir, args.tests_dir)
        return interactive(args.templates_dir)
    except (OSError, ValueError, KeyError, yaml.YAMLError) as error:
        print(f"Ошибка: {error}", file=sys.stderr)
        return 1


if __name__ == "__main__":
    raise SystemExit(main())

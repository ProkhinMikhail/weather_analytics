import argparse
import json
import os
from datetime import datetime, timezone

import pandas as pd
import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt

from jinja2 import Environment, FileSystemLoader
from xhtml2pdf import pisa


def load_manifest(manifest_path: str) -> dict:
    with open(manifest_path, "r", encoding="utf-8") as f:
        return json.load(f)


def build_chart(csv_path: str, x_field: str, y_fields: list, chart_type: str,
                 title: str, charts_dir: str, chart_index: int) -> str:

    df = pd.read_csv(csv_path)

    fig, ax = plt.subplots(figsize=(8, 4))

    if chart_type == "bar":
        df.plot(x=x_field, y=y_fields, kind="bar", ax=ax)
    else:
        df.plot(x=x_field, y=y_fields, kind="line", marker="o", ax=ax)

    ax.set_title(title)
    ax.set_xlabel(x_field)
    ax.tick_params(axis="x", rotation=45)
    fig.tight_layout()

    chart_filename = f"chart_{chart_index}.png"
    chart_path = os.path.join(charts_dir, chart_filename)
    fig.savefig(chart_path, dpi=120)
    plt.close(fig)

    return chart_path


def load_table_records(csv_path: str) -> list:
    """Читает CSV и возвращает список словарей для рендера в HTML-таблице."""
    if not csv_path or not os.path.exists(csv_path):
        return []
    df = pd.read_csv(csv_path)
    df = df.fillna("")
    return df.to_dict(orient="records")


def main():
    parser = argparse.ArgumentParser(description="Генерация PDF-отчёта по погодным данным")
    parser.add_argument("--manifest", required=True, help="Путь к manifest.json")
    parser.add_argument("--output", required=True, help="Путь для сохранения итогового PDF")
    args = parser.parse_args()

    manifest_path = args.manifest
    manifest_dir = os.path.dirname(os.path.abspath(manifest_path))
    output_pdf_path = args.output

    manifest = load_manifest(manifest_path)

    output_dir = os.path.dirname(os.path.abspath(output_pdf_path))
    charts_dir = os.path.join(output_dir, "charts")
    os.makedirs(charts_dir, exist_ok=True)

    sections_rendered = []
    for index, section in enumerate(manifest.get("sections", [])):
        csv_path = os.path.join(manifest_dir, section["csv_file"])
        chart_path = build_chart(
            csv_path=csv_path,
            x_field=section["x_field"],
            y_fields=section["y_fields"],
            chart_type=section.get("chart_type", "line"),
            title=section["title"],
            charts_dir=charts_dir,
            chart_index=index,
        )
        sections_rendered.append({
            "title": section["title"],
            "chart_image": chart_path.replace("\\", "/"),
        })

    anomalies_csv = manifest.get("anomalies_csv")
    forecast_csv = manifest.get("forecast_csv")
    comparison_csv = manifest.get("comparison_csv")

    anomalies = load_table_records(
        os.path.join(manifest_dir, anomalies_csv) if anomalies_csv else None
    )
    forecast = load_table_records(
        os.path.join(manifest_dir, forecast_csv) if forecast_csv else None
    )
    comparison = load_table_records(
        os.path.join(manifest_dir, comparison_csv) if comparison_csv else None
    )

    template_dir = os.path.join(os.path.dirname(os.path.abspath(__file__)), "templates")
    env = Environment(loader=FileSystemLoader(template_dir))
    template = env.get_template("report_template.html")

    METRIC_LABELS = {
        "temperature": "Temperature",
        "humidity": "Humidity",
        "pressure": "Pressure",
        "wind_speed": "Wind Speed",
        "precipitation": "Precipitation",
    }

    forecast_metric_label = METRIC_LABELS.get(manifest.get("forecast_metric", ""), "")

    html_content = template.render(
        title=manifest.get("title", "Weather Analytics Report"),
        city=manifest.get("city", ""),
        period_from=manifest.get("period_from", ""),
        period_to=manifest.get("period_to", ""),
        generated_at=datetime.now(timezone.utc).strftime("%Y-%m-%d %H:%M UTC"),
        sections=sections_rendered,
        anomalies=anomalies,
        forecast=forecast,
        forecast_metric_label=forecast_metric_label,
        comparison=comparison,
    )

    with open(output_pdf_path, "wb") as pdf_file:
        pisa_status = pisa.CreatePDF(html_content, dest=pdf_file)

    if pisa_status.err:
        print("Ошибка при генерации PDF")
    else:
        print(f"Report generated: {output_pdf_path}")

        print(f"Report generated: {output_pdf_path}")


if __name__ == "__main__":
    main()
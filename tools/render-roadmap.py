"""Render the README roadmap as a self-contained SVG."""
import re
from pathlib import Path
from html import escape

readme = Path("README.md").read_text()
section = readme.split("## Development progress", 1)[1].split("\n## ", 1)[0]
rows = re.findall(r"^\| (.+?) \| (Complete|In progress|Planned) \|$", section, re.M)
if not rows:
    raise SystemExit("No roadmap milestones found")
done = sum(status == "Complete" for _, status in rows)
total = len(rows)
pct = round(100 * done / total)
active = next((name for name, status in rows if status == "In progress"), "Roadmap tracking")
svg = f'''<svg xmlns="http://www.w3.org/2000/svg" width="900" height="210" viewBox="0 0 900 210" role="img" aria-label="Roadmap {pct}% complete">
<defs>
<linearGradient id="bg" x2="1" y2="1"><stop stop-color="#34435a"/><stop offset=".45" stop-color="#111827"/><stop offset="1" stop-color="#080e19"/></linearGradient>
<linearGradient id="chrome"><stop stop-color="#64748b"/><stop offset=".48" stop-color="#e2e8f0"/><stop offset="1" stop-color="#60a5fa"/></linearGradient>
<linearGradient id="edge"><stop stop-color="#94a3b8"/><stop offset="1" stop-color="#334155"/></linearGradient>
</defs>
<rect x="1" y="1" width="898" height="208" rx="16" fill="url(#bg)" stroke="url(#edge)"/>
<g font-family="system-ui, -apple-system, sans-serif">
<text x="32" y="38" fill="#cbd5e1" font-size="15" letter-spacing="3">METALSCALER / DEVELOPMENT</text>
<circle cx="720" cy="33" r="7" fill="#22c55e" opacity=".5"><animate attributeName="r" values="7;15;7" dur="2s" repeatCount="indefinite"/><animate attributeName="opacity" values=".65;0;.65" dur="2s" repeatCount="indefinite"/></circle>
<circle cx="720" cy="33" r="5" fill="#4ade80"/>
<text x="736" y="38" fill="#86efac" font-size="12" letter-spacing="1">ACTIVE RESEARCH</text>
<text x="32" y="89" fill="#f1f5f9" font-size="23" font-weight="600">Development roadmap</text>
<text x="868" y="91" text-anchor="end" fill="#e2e8f0" font-size="44" font-weight="700">{pct}%</text>
<rect x="32" y="108" width="836" height="20" rx="10" fill="#293548" stroke="#475569"/>
<rect x="32" y="108" width="{836 * done / total:.2f}" height="20" rx="10" fill="url(#chrome)"/>
<text x="32" y="155" fill="#cbd5e1" font-size="14" letter-spacing="1">{done:02d} / {total:02d} MILESTONES VALIDATED</text>
<text x="32" y="184" fill="#94a3b8" font-size="14">CURRENT FOCUS: {escape(active)}</text>
</g></svg>
'''
Path("assets/development-progress.svg").write_text(svg)

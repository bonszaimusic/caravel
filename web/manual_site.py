#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 bonszaimusic
"""Build the Caravel manual website from docs/manual (the same sources the gate checks).

  python3 web/manual_site.py [--out DIR] [--pdf] [--check]

Writes a static site meant to sit at <site>/manual/: a landing page with chapter tiles, one page per chapter with a
chapter sidebar, the screen reference, a client-side search (search-index.js, works from file:// too), print.html
with the whole manual and, with --pdf, caravel-manual.pdf printed from it by headless Chrome. The firmware version
badge comes from the newest released CHANGELOG.md heading. --check checks every link and anchor inside the output.
web/pages_site.sh builds it from main into the Pages site at /manual/ (--release --check); deploying stays the Pages
workflow's separately run job.
"""
import argparse
import html
import json
from pathlib import Path
import re
import shutil
import subprocess
import sys

HERE = Path(__file__).resolve().parent
ROOT = HERE.parent
sys.path.insert(0, str(HERE))
sys.path.insert(0, str(ROOT / 'tools'))
import make_site            # noqa: E402  the shared look and the pixel ship
import tutorial_pages       # noqa: E402  the tutorial pages' CSS (cards, code, tables)
import manual as M          # noqa: E402  chapters, groups, headings

DOCS = ROOT / 'docs/manual'
CHROME = '/Applications/Google Chrome.app/Contents/MacOS/Google Chrome'
e = html.escape

CSS = r"""
.layout{display:grid;grid-template-columns:250px minmax(0,1fr);gap:34px;max-width:1180px;margin:auto;padding:22px 20px 64px}
.layout main{max-width:none;margin:0;padding:0;min-width:0}
.side{position:sticky;top:0;align-self:start;max-height:100vh;overflow:auto;padding:4px 0 24px;font-size:14px}
.side .grp{font:700 10px/1.4 var(--mono);letter-spacing:.14em;text-transform:uppercase;color:var(--cy);margin:18px 0 6px}
.side a{display:block;color:var(--text);text-decoration:none;padding:4px 8px;border-radius:6px;line-height:1.35}
.side a:hover{background:var(--surf)}.side a.cur{background:var(--amb);color:var(--onamb);font-weight:600}
.side a .n{display:inline-block;min-width:22px;font:700 12px/1 var(--mono);color:var(--dim)}.side a.cur .n{color:var(--onamb)}
.side a.stub{color:var(--dim)}.side .subs a{padding-left:30px;font-size:13px;color:var(--dim)}.side .subs a:hover{color:var(--text)}
.side summary{display:none}
.search{position:relative;margin:0 0 6px}.search input{width:100%;box-sizing:border-box;font:14px/1.2 -apple-system,BlinkMacSystemFont,sans-serif;padding:9px 12px;border-radius:8px;
  border:1px solid var(--raise);background:var(--box);color:var(--text)}.search input:focus{outline:2px solid var(--cy);border-color:var(--cy)}
.hits{position:absolute;z-index:5;left:0;right:0;top:calc(100% + 4px);background:var(--box);border:1px solid var(--raise);border-radius:10px;box-shadow:0 12px 30px #0008;max-height:60vh;overflow:auto}
.hits:empty{display:none}.hits a{display:block;padding:8px 12px;border-bottom:1px solid var(--line);text-decoration:none;color:var(--text)}.hits a:last-child{border-bottom:0}
.hits a small{display:block;color:var(--dim);font-size:12px}.hits a:hover,.hits a.sel{background:var(--surf)}.hits mark{background:none;color:var(--amb);font-weight:700}
.hits .none{padding:10px 12px;color:var(--dim);font-size:13px}
.doc h1 .cn,.tile .cn{display:inline-grid;place-items:center;min-width:1.4em;height:1.4em;padding:0 .2em;border-radius:.28em;background:var(--amb);color:var(--onamb);font:800 .62em/1 var(--mono);vertical-align:.18em;margin-right:.35em}
.doc h2{font-size:26px;margin:42px 0 12px;padding-top:14px;border-top:1px solid var(--line);scroll-margin-top:12px}
.doc h2 .sn{font:700 .72em var(--mono);color:var(--amb);margin-right:.5em}
.doc h3{font-size:19px;margin:28px 0 8px;scroll-margin-top:12px}.doc h4{margin:22px 0 6px}
.doc ul,.doc ol{padding-left:24px;margin:0 0 14px}.doc li{margin:5px 0}.doc li>p{margin:0}
.doc pre code{border:0;background:none;padding:0;font:inherit}
.doc pre{background:var(--surf);border:1px solid var(--raise);border-radius:8px;padding:12px 14px;overflow-x:auto;font:13px/1.5 var(--mono)}
.doc img.shot{display:block;width:256px;max-width:100%;height:auto;image-rendering:pixelated;border:1px solid var(--raise);border-radius:6px;background:#000;margin:8px 0 4px}
.doc table.gal{table-layout:fixed}.doc table.gal td{border:0;padding:8px 10px 14px 0;font-size:14px;line-height:1.45;color:var(--dim)}
.doc table.gal td strong{color:var(--text)}.doc table.gal img.shot{width:100%;max-width:240px;margin:0 0 6px}
.doc img.fig.dev{max-width:860px}
.doc img.fig{display:block;width:100%;max-width:620px;height:auto;margin:14px 0 4px}
.doc .toc{border:1px solid var(--line);background:var(--box);border-radius:12px;padding:12px 18px;margin:16px 0 8px}.doc .toc ul{margin:0}
.doc .toc>b{display:block;font:700 10px/1.4 var(--mono);letter-spacing:.14em;text-transform:uppercase;color:var(--dim);margin-bottom:4px}
.viewsw{display:flex;flex-wrap:wrap;gap:6px;align-items:center;margin:0 0 20px;font:600 11px/1.4 var(--mono);letter-spacing:.06em}
.viewsw>span{color:var(--dim);margin-right:4px;text-transform:uppercase;letter-spacing:.14em}
.viewsw button{font:inherit;padding:5px 11px;border-radius:999px;border:1px solid var(--raise);background:var(--surf);color:var(--text);cursor:pointer}
.viewsw button[aria-pressed=true]{background:var(--amb);border-color:var(--amb);color:var(--onamb)}
html[data-view=play-all] [data-views]:not([data-views~="play-all"]),html[data-view=play-lean] [data-views]:not([data-views~="play-lean"]),
html[data-view=build] [data-views]:not([data-views~="build"]),.vgone{display:none!important}
.vempty{display:none;padding:12px 16px;border:1px dashed var(--raise);border-radius:10px;color:var(--dim)}
html[data-view=play-all] .vempty[data-empty~="play-all"],html[data-view=play-lean] .vempty[data-empty~="play-lean"],
html[data-view=build] .vempty[data-empty~="build"]{display:block}
@media print{.viewsw,.vempty{display:none!important}}
.where{display:flex;flex-wrap:wrap;gap:6px;align-items:center;margin:-6px 0 18px;font-size:14px;color:var(--dim)}.where .how{margin-left:6px}.lv,.scope{font:700 10px/1.6 var(--mono);letter-spacing:.08em;padding:1px 8px;border-radius:999px;border:1px solid var(--cy);color:var(--cy);white-space:nowrap}.lv.off{border-color:var(--line);color:var(--dim);opacity:.65}.scope.glo{border-color:var(--amb);color:var(--amb)}
.covers{margin-top:34px;color:var(--dim);font-size:13px;font-style:italic}.k.btn{font-weight:700}
.lede{color:var(--dim);font-size:18px;max-width:70ch}
.stubnote{border:1px dashed var(--raise);border-radius:10px;padding:10px 16px;color:var(--dim);margin:16px 0}
.tested{border:1px solid var(--line);border-radius:12px;background:var(--box);margin:16px 0;overflow:hidden}
.tested>b{display:flex;justify-content:space-between;gap:10px;flex-wrap:wrap;padding:8px 14px;background:var(--surf);font:700 10px/1.5 var(--mono);letter-spacing:.14em;text-transform:uppercase;color:var(--cy)}
.tested>b span{color:var(--dim)}.tested table{margin:0}.tested td{padding:7px 14px;font-size:14px}.tested td.n{width:1%;font:700 12px var(--mono);color:var(--amb)}
.tested td.to{width:1%;color:var(--dim)}.tested td.what{font-weight:600}
.k{display:inline-block;font:600 12px/1.25 var(--mono);padding:2px 6px;margin:1px 2px 1px 0;border:1px solid var(--raise);border-bottom-width:2px;border-radius:5px;background:var(--surf);white-space:nowrap}
.k.ctx{border-color:var(--cy);color:var(--cy);background:none}
.lcd{display:inline-block;font:700 12px/1.25 var(--mono);padding:2px 7px;margin:1px 2px 1px 0;border-radius:4px;background:#000;color:#ffaa29;white-space:nowrap}
.lcd small{font:600 9px var(--mono);color:#9a8a6b;margin-right:4px;letter-spacing:.08em}
.hero2{display:grid;grid-template-columns:minmax(0,1.3fr) minmax(0,1fr);gap:24px;align-items:center;padding:28px 30px;border:1px solid var(--line);border-radius:18px;
  background:radial-gradient(120% 140% at 100% 0%,color-mix(in srgb,var(--amb) 14%,transparent),transparent 55%),var(--box)}
.hero2 h1{margin:6px 0 10px}.hero2 .search{max-width:420px;margin-top:16px}.hero2 .actions{margin-top:14px}
.badge{display:inline-flex;gap:6px;align-items:center;font:700 11px/1 var(--mono);letter-spacing:.1em;padding:6px 10px;border-radius:99px;border:1px solid var(--amb);color:var(--amb)}
.badge.pre{border-color:var(--raise);color:var(--dim)}
.tiles{display:grid;grid-template-columns:repeat(auto-fill,minmax(250px,1fr));gap:14px;margin:14px 0 0}
.tile{position:relative;display:flex;flex-direction:column;gap:6px;padding:16px 18px;background:var(--box);border:1px solid var(--line);border-radius:14px;color:var(--text);text-decoration:none}
.tile:hover{border-color:var(--amb)}.tile h3{margin:0;font-size:19px;line-height:1.25}.tile p{margin:0;color:var(--dim);font-size:14px;line-height:1.5}
.tile .st{margin-top:auto;padding-top:6px;font:700 10px/1.4 var(--mono);letter-spacing:.1em;text-transform:uppercase;color:var(--cy)}.tile.stub{border-style:dashed}.tile.stub .st{color:var(--dim)}
.grouph{margin:40px 0 0;font-size:24px}.grouph small{font:600 13px/1.4 -apple-system,sans-serif;color:var(--dim);margin-left:10px}
@media(max-width:900px){.layout{grid-template-columns:1fr;gap:10px}.side{position:static;max-height:none}.side summary{display:block;cursor:pointer;font:700 12px var(--mono);letter-spacing:.1em;color:var(--amb);padding:8px 0}
 .hero2{grid-template-columns:1fr;padding:20px 18px}}
@media print{.site,.side,.search,.pager,footer,.actions{display:none!important}.layout{display:block;padding:0}body{background:#fff;color:#000;font-size:11pt}
 :root{--bg:#fff;--box:#fff;--surf:#f3f3f3;--line:#ccc;--raise:#bbb;--text:#000;--dim:#444;--amb:#963e10;--cy:#0b6a7a;--onamb:#fff}
 .doc h1{page-break-before:always;break-before:page}.doc>section:first-child h1{break-before:auto}.tested,.doc pre,table,img{break-inside:avoid}a{color:inherit;text-decoration:none}}
"""

VIEW_HEAD = ("<script>(function(){var v=new URLSearchParams(location.search).get('view');"
             "try{v=v||localStorage.getItem('caravel-manual-view')}catch(e){}document.documentElement.setAttribute('data-view',v||'any');})()</script>")
VIEW_JS = r"""(function(){
var h=document.documentElement;
function tidy(){document.querySelectorAll('.doc ul, .doc table.pmap').forEach(function(l){
  var rows=l.tagName=='UL'?l.children:l.querySelectorAll('tr[data-views]');
  var any=[].some.call(rows,function(r){return getComputedStyle(r).display!='none';});
  var box=l.tagName=='UL'?l:l.closest('.table-wrap');box.classList.toggle('vgone',!any);
  var p=box.previousElementSibling;if(p&&p.tagName=='P'&&(l.tagName!='UL'||/^\s*[A-Z#]\s*$/.test(p.textContent)))p.classList.toggle('vgone',!any);});}
function set(v){h.setAttribute('data-view',v);try{localStorage.setItem('caravel-manual-view',v)}catch(e){}
 document.querySelectorAll('.viewsw button').forEach(function(b){b.setAttribute('aria-pressed',b.getAttribute('data-view-set')==v?'true':'false');});
 var u=new URL(location.href);if(v=='any')u.searchParams.delete('view');else u.searchParams.set('view',v);history.replaceState(null,'',u);tidy();}
document.querySelectorAll('[data-view-set]').forEach(function(b){b.addEventListener('click',function(ev){ev.preventDefault();set(b.getAttribute('data-view-set'));});});
set(h.getAttribute('data-view')||'any');
})();
"""
SEARCH_JS = r"""(function(){
var I=window.MANUAL_INDEX||[],root=document.currentScript.getAttribute('data-root');
function norm(s){return s.toLowerCase();}
function esc(s){return s.replace(/[&<>"]/g,function(c){return{'&':'&amp;','<':'&lt;','>':'&gt;','"':'&quot;'}[c];});}
function mark(s,ws){s=esc(s);ws.forEach(function(w){if(!w)return;s=s.replace(new RegExp('('+w.replace(/[.*+?^${}()|[\]\\]/g,'\\$&')+')','ig'),'<mark>$1</mark>');});return s;}
function find(q){var ws=norm(q).split(/\s+/).filter(Boolean);if(!ws.length)return[];var out=[],vw=document.documentElement.getAttribute('data-view');
 I.forEach(function(d){if(vw&&vw!='any'&&d.v&&d.v.indexOf(vw)<0)return;var t=norm(d.t),x=norm(d.x),s=0;for(var i=0;i<ws.length;i++){var w=ws[i];if(t.indexOf(w)>=0)s+=10;else if(x.indexOf(w)>=0)s+=1;else return;}
  out.push([s+(d.k=='c'?2:0),d]);});
 out.sort(function(a,b){return b[0]-a[0];});return out.slice(0,12).map(function(a){return a[1];});}
function snippet(x,ws){var l=norm(x),i=l.indexOf(ws[0]||'');if(i<0)i=0;var a=Math.max(0,i-50);return(a?'…':'')+x.slice(a,a+140)+(a+140<x.length?'…':'');}
document.querySelectorAll('.search').forEach(function(box){var inp=box.querySelector('input'),hits=box.querySelector('.hits'),sel=-1;
 function show(){var q=inp.value.trim(),r=find(q),ws=norm(q).split(/\s+/).filter(Boolean);sel=-1;
  if(!q){hits.innerHTML='';return;}
  hits.innerHTML=r.length?r.map(function(d){return '<a href="'+root+d.u+'">'+mark(d.t,ws)+'<small>'+esc(d.c)+' · '+mark(snippet(d.x,ws),ws)+'</small></a>';}).join(''):'<div class="none">Nothing found.</div>';}
 inp.addEventListener('input',show);
 inp.addEventListener('keydown',function(ev){var as=hits.querySelectorAll('a');if(!as.length)return;
  if(ev.key=='ArrowDown'||ev.key=='ArrowUp'){ev.preventDefault();if(sel>=0)as[sel].classList.remove('sel');sel=(sel+(ev.key=='ArrowDown'?1:as.length-1))%as.length;as[sel].classList.add('sel');as[sel].scrollIntoView({block:'nearest'});}
  else if(ev.key=='Enter'){location.href=as[Math.max(sel,0)].href;}else if(ev.key=='Escape'){inp.value='';show();}});
 document.addEventListener('click',function(ev){if(!box.contains(ev.target))hits.innerHTML='';});});
})();
"""


# ------------------------------------------------------------------- sources ---
def released_version(root=ROOT):
    m = re.search(r'^## \[(\d+\.\d+\.\d+)\]', (root / 'CHANGELOG.md').read_text(), re.M)
    if not m:
        raise SystemExit('CHANGELOG.md has no released version heading')
    return m.group(1)


def chapters():
    """[(chapter tuple, text, stub)]"""
    out = []
    for c in M.CHAPTERS:
        t = M.chapter_file(c).read_text()
        out.append((c, t, '<!-- manual:stub -->' in t))
    return out


def screens():
    return sorted(p for p in (DOCS / 'screens').glob('*.md') if p.name != 'README.md')


def out_path(src):
    """docs/manual source path -> output path relative to the site's manual/ folder"""
    rel = src.resolve().relative_to(DOCS.resolve()).as_posix()
    if rel == 'README.md':
        return 'index.html'
    if rel == 'screens/README.md':
        return 'screens/index.html'
    m = re.fullmatch(r'\d\d-([a-z0-9-]+)\.md', rel)
    if m:
        return m.group(1) + '/index.html'
    m = re.fullmatch(r'screens/([a-z0-9-]+)\.md', rel)
    if m:
        return 'screens/%s/index.html' % m.group(1)
    return rel


def rel_url(frm, to):
    """relative URL from output page frm to output path to (both relative to manual/)"""
    up = frm.count('/')
    return '../' * up + to


# ------------------------------------------------------------------ markdown ---
class Page:
    def __init__(self, src, out):
        self.src, self.out = src, out

    def link(self, href):
        if re.match(r'[a-z]+:', href) or href.startswith('#'):
            return href
        path, _, frag = href.partition('#')
        target = (self.src.parent / path).resolve()
        try:
            to = out_path(target)
        except ValueError:
            return href                     # outside the manual: left alone (the checker reports it)
        return rel_url(self.out, to) + ('#' + frag if frag else '')


def inline(s, page):
    parts = re.split(r'(`[^`]+`)', s)
    out = []
    for p in parts:
        if p.startswith('`') and p.endswith('`') and len(p) > 1:
            out.append('<code>%s</code>' % e(p[1:-1]))
            continue
        p = e(p, quote=False).replace('&lt;br&gt;', '<br>')
        p = re.sub(r'\[(FX|SEL|SCL|ENV|LFO|EDIT|GLO|HOME|SAVE|ARP|SEQ|PLAY|REC|OCT\+|OCT-)\](?!\()', r'<span class="k btn">\1</span>', p)
        p = re.sub(r'!\[([^\]]*)\]\(([^)]+)\)', lambda m: '<img class="%s" alt="%s" src="%s">' % (('fig dev' if '/dev-' in m.group(2) else 'fig') if m.group(2).endswith('.svg') else 'shot', m.group(1), e(page.link(m.group(2)))), p)
        p = re.sub(r'\[([^\]]+)\]\(([^)]+)\)', lambda m: '<a href="%s">%s</a>' % (e(page.link(m.group(2))), m.group(1)), p)
        p = re.sub(r'\*\*(.+?)\*\*', r'<strong>\1</strong>', p)
        p = re.sub(r'(?<![\w*])\*([^*\s][^*]*?)\*(?![\w*])', r'<em>\1</em>', p)
        out.append(p)
    return ''.join(out)


def keys_html(steps):
    out = []
    for s in [x.strip() for x in steps.split(',') if x.strip()]:
        out.append('<span class="k%s">%s</span>' % (' ctx' if s in ('in BUILD', 'in PLAY', 'in PLAY LEAN') else '', e(s)))
    return ''.join(out)


def expect_html(ex):
    ex = ex.strip()
    if ex == 'no message':
        return '<span class="lcd"><small>NO MESSAGE</small></span>'
    out = []
    for m in re.finditer(r'(header )?"([^"]+)"', ex):
        out.append('<span class="lcd">%s%s</span>' % ('<small>HEADER</small>' if m.group(1) else '', e(m.group(2))))
    return ''.join(out)


def tested_block(kind, body):
    lines = [l for l in body.splitlines() if l.strip() and not l.startswith('#')]
    rows = []
    if kind == 'manual-example':
        for l in lines:
            st, ex = l.split('->', 1)
            rows.append('<tr><td>%s</td><td class="to">→</td><td>%s</td></tr>' % (keys_html(st), expect_html(ex)))
        head = 'Examples<span>each line runs on the emulator from power-on</span>'
    else:
        for n, l in enumerate(lines, 1):
            what, rest = l.split('|', 1)
            st, ex = rest.split('->', 1)
            rows.append('<tr><td class="n">%d</td><td class="what">%s</td><td>%s</td><td class="to">→</td><td>%s</td></tr>'
                        % (n, e(what.strip()), keys_html(st), expect_html(ex)))
        head = 'Walkthrough, as tested<span>one device, step after step, on the emulator</span>'
    return '<div class="tested"><b>%s</b><div class="table-wrap"><table>%s</table></div></div>' % (head, ''.join(rows))


def where_html(t, page):
    """the line tools/manual.py writes under a page's heading -> level chips, the way in, the scope chip"""
    m = re.match(r'\*\*Where:\*\* PLAY\u00b7ALL ([\u25cf\u25cb]) \u00b7 PLAY\u00b7LEAN ([\u25cf\u25cb]) \u00b7 BUILD ([\u25cf\u25cb]) '
                 r'\u2014 (.*?)(?: \u00b7 applies to: (this track|all tracks))?$', t)
    if not m:
        raise ValueError('a Where line the site cannot read (tools/manual.py where_line changed?): ' + t)
    chip = lambda name, on: '<span class="lv%s">%s %s</span>' % ('' if on == '\u25cf' else ' off', on, name)
    scope = ''
    if m.group(5):
        scope = '<span class="scope %s">%s</span>' % (('trk', 'THIS TRACK') if m.group(5) == 'this track' else ('glo', 'ALL TRACKS'))
    return '<div class="where">%s%s%s%s<span class="how">%s</span></div>' % (
        chip('PLAY ALL', m.group(1)), chip('PLAY LEAN', m.group(2)), chip('BUILD', m.group(3)), scope, inline(m.group(4), page))


VIEWS = M.VIEWS
VIEW_NAMES = [('any', 'All pages'), ('play-all', 'PLAY ALL pages'), ('play-lean', 'PLAY LEAN pages'), ('build', 'BUILD pages')]


def where_views(t):
    """the views of a Where line: PLAY ALL, PLAY LEAN, BUILD with a filled dot"""
    m = re.match(r'\*\*Where:\*\* PLAY\u00b7ALL ([\u25cf\u25cb]) \u00b7 PLAY\u00b7LEAN ([\u25cf\u25cb]) \u00b7 BUILD ([\u25cf\u25cb])', t)
    if not m:
        raise ValueError('a Where line the site cannot read: ' + t)
    return {v for v, d in zip(VIEWS, m.groups()) if d == '\u25cf'}


def map_row_views(cells):
    """a row of the page map (chapter 2): In PLAY (set ALL) | Also in LEAN | In BUILD | Explained in"""
    v = set()
    if not cells[0].startswith('\u2014'):
        v.add('play-all')
        if cells[1] == '\u25cf':
            v.add('play-lean')
    if cells[2] != '\u2014':
        v.add('build')
    return v


def views_attr(v):
    return ' '.join(x for x in VIEWS if x in v)


def chapter_views(chs):
    """{chapter key: views}: a button's chapter has the views of its button's pages in the page map of chapter 2 (written
    by tools/manual.py from the firmware); every other chapter has all of them"""
    wf = next(t for c, t, _ in chs if c[1] == 'workflow')
    block = re.search(r'<!-- manual:pagemap -->\n(.*?)<!-- /manual:pagemap -->', wf, re.S).group(1)
    per, btn = {}, None
    for line in block.splitlines():
        m = re.match(r'\*\*\[(\w+)\]\*\*', line)
        if m:
            btn = m.group(1); per[btn] = set(); continue
        cells = [x.strip() for x in line.strip().strip('|').split('|')]
        if btn and line.startswith('|') and len(cells) == 4 and not cells[0].startswith(('In PLAY', '---')):
            per[btn] |= map_row_views(cells)
    out = {}
    for c, t, _ in chs:
        b = next((k for k, x in M.BUTTON_CHAPTER.items() if x == c[1]), None)
        out[c[1]] = per.get(b, set()) if b else set(VIEWS)
    return out


def render(text, page, number_h1=True, general=None, views_out=None):
    """markdown of docs/manual -> (html, [(level, title, anchor)]). Each ## and ### becomes a <div class="sec"
    data-views="..."> with the views of its Where lines (a ## also those of its ###); one without gets `general` (all views
    if None). views_out, a dict, receives {anchor: views}."""
    text = re.sub(r'<!-- manual:toc -->.*?<!-- /manual:toc -->\n?', '', text, flags=re.S)
    text = re.sub(r'<!-- manual:summary -->.*?<!-- /manual:summary -->\n?', '', text, flags=re.S)
    stub = '<!-- manual:stub -->' in text
    lines = text.split('\n')
    out, heads, used, i = [], [], {}, 0
    para, lst = [], None
    opened, own, kids, cur = [], {}, {}, ['', '']                   # open section levels; {anchor: views}; ## -> its ###

    def flush():
        nonlocal para
        if para:
            t = ' '.join(para)
            if t.startswith('**Where:**'):
                own.setdefault(cur[1] or cur[0], set()).update(where_views(t))
                out.append(where_html(t, page))
            else:
                out.append('<p>%s</p>' % inline(t, page))
            para = []

    def close_list():
        nonlocal lst
        if lst:
            items = ''
            for it in lst[1]:
                t = ' '.join(it)
                vm = re.search(r'\s*<!-- views: ([a-z -]*) -->\s*$', t)
                if vm:
                    t = t[:vm.start()]
                items += '<li%s>%s</li>' % (' data-views="%s"' % vm.group(1) if vm else '', inline(t, page))
            out.append('<%s>%s</%s>' % (lst[0], items, lst[0]))
            lst = None

    while i < len(lines):
        line = lines[i]
        if line.startswith('<!--'):
            flush(); close_list()
            while '-->' not in lines[i]:
                i += 1
            if 'manual:stub' in line:
                out.append('<p class="stubnote">This part of the manual is not written yet.</p>')
            i += 1
            continue
        if line.startswith('```'):
            flush(); close_list()
            kind = line[3:].strip()
            j = i + 1
            while not lines[j].startswith('```'):
                j += 1
            body = '\n'.join(lines[i + 1:j])
            out.append(tested_block(kind, body) if kind in ('manual-example', 'manual-walkthrough')
                       else '<pre><code>%s</code></pre>' % e(body))
            i = j + 1
            continue
        m = re.match(r'(#{1,4}) (.+)', line)
        if m:
            flush(); close_list()
            lv, t = len(m.group(1)), m.group(2)
            a = M.anchor(t, used) if lv > 1 else 'top'
            heads.append((lv, t, a))
            if lv == 2 or (lv == 3 and cur[0]):
                while opened and opened[-1] >= lv:
                    out.append('</div>'); opened.pop()
                out.append('<div class="sec" data-views="\x00%s\x00">' % a); opened.append(lv)
                if lv == 2:
                    cur[0], cur[1] = a, ''; kids[a] = []
                else:
                    cur[1] = a; kids[cur[0]].append(a)
            n = re.match(r'(\d+(?:\.\d+)?) (.+)', t)
            if lv == 1 and n and number_h1:
                h = '<span class="cn">%s</span>%s' % (n.group(1), e(n.group(2)))
            elif lv == 2 and n:
                h = '<span class="sn">%s</span>%s' % (n.group(1), e(n.group(2)))
            else:
                h = inline(t, page)
            out.append('<h%d id="%s">%s</h%d>' % (lv, a, h, lv))
            i += 1
            continue
        if line.startswith('|'):
            flush(); close_list()
            rows = []
            while i < len(lines) and lines[i].startswith('|'):
                rows.append([c.strip() for c in lines[i].strip().strip('|').split('|')])
                i += 1
            head, body = rows[0], [r for r in rows[2:]]
            if all(c.startswith('![') or not c for r in body for c in r) and not any(head):
                t = ''.join('<tr>%s</tr>' % ''.join('<td>%s</td>' % inline(c, page) for c in r) for r in body)
                out.append('<div class="table-wrap"><table class="gal">%s</table></div>' % t)
            else:
                pm = head and head[0] == 'In PLAY (set ALL)'                # the page map: each row carries its views
                t = '<tr>%s</tr>' % ''.join('<th>%s</th>' % inline(c, page) for c in head)
                t += ''.join('<tr%s>%s</tr>' % (' data-views="%s"' % views_attr(map_row_views(r)) if pm else '',
                                                ''.join('<td>%s</td>' % inline(c, page) for c in r)) for r in body)
                out.append('<div class="table-wrap"><table%s>%s</table></div>' % (' class="pmap"' if pm else '', t))
            continue
        m = re.match(r'( *)([-*]|\d+\.) (.*)', line)
        if m and len(m.group(1)) < 2:
            flush()
            kind = 'ol' if m.group(2)[0].isdigit() else 'ul'
            if not lst or lst[0] != kind:
                close_list(); lst = (kind, [])
            lst[1].append([m.group(3)])
            i += 1
            continue
        if lst and line.startswith('  ') and line.strip():
            lst[1][-1].append(line.strip())
            i += 1
            continue
        if not line.strip():
            flush(); close_list()
            i += 1
            continue
        close_list()
        para.append(line.strip())
        i += 1
    flush(); close_list()
    out += ['</div>'] * len(opened)
    gen = set(VIEWS) if general is None else general
    final = {}
    for a, ks in kids.items():
        for k in ks:
            final[k] = own.get(k) or own.get(a) or gen                  # a ### without Where line: its ##'s
        final[a] = (own.get(a, set()).union(*[own.get(k, set()) for k in ks])) or gen
    if views_out is not None:
        views_out.update(final)
    return re.sub(r'\x00(.*?)\x00', lambda m: views_attr(final[m.group(1)]), '\n'.join(out)), heads, stub


def plain(text):
    """searchable text of a markdown part"""
    text = re.sub(r'<!-- manual:(toc|summary) -->.*?<!-- /manual:\1 -->', ' ', text, flags=re.S)
    text = re.sub(r'<!--.*?-->', ' ', text, flags=re.S)
    text = re.sub(r'^#+ .*$', ' ', text, flags=re.M)
    text = re.sub(r'-{3,}', ' ', text)
    text = re.sub(r'!\[[^\]]*\]\([^)]*\)', ' ', text)
    text = re.sub(r'\[([^\]]+)\]\([^)]*\)', r'\1', text)
    text = re.sub(r'[`*|#>]', ' ', text).replace('->', ' ')
    return ' '.join(text.split())


def parts(text):
    """[(title, anchor, text)] split at ## headings (the first part is the chapter intro)"""
    hs = [h for h in M.headings(text) if h[1] == 2]
    bounds = [0] + [h[0] for h in hs] + [len(text)]
    out = []
    for k in range(len(bounds) - 1):
        title, a = (hs[k - 1][2], hs[k - 1][3]) if k else ('', '')
        out.append((title, a, text[bounds[k]:bounds[k + 1]]))
    return out


# --------------------------------------------------------------------- pages ---
def view_switch():
    return ('<div class="viewsw" role="group" aria-label="View"><span>View</span>%s</div>'
            % ''.join('<button type="button" data-view-set="%s" aria-pressed="false">%s</button>' % (k, e(n)) for k, n in VIEW_NAMES))


def shell(title, body, out, version, pre, side=None, views=True):
    look = make_site.look_css((HERE / 'index_pkg.html').read_text())
    up = '../' * out.count('/')
    site = up + '../'
    nav = [('INSTALL', 'webapp/installer/'), ('EMULATOR', 'emulator/'), ('TUTORIALS', 'tutorials/'), ('SOUNDS', 'sounds/')]
    links = ''.join('<a href="%s%s">%s</a>' % (site, h, l) for l, h in nav)
    links += '<a href="%sindex.html" aria-current="page">MANUAL</a>' % up
    main = '<main class="doc">%s%s</main>' % (view_switch() if views else '', body)
    inner = ('<div class="layout"><aside class="side">%s</aside>%s</div>' % (side, main)) if side is not None else \
            '<div class="layout" style="display:block;max-width:1080px">%s</div>' % main
    pill = 'v%s%s' % (e(version), ' · preview' if pre else '')
    return ('<!doctype html><html lang="en"><head><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1">'
            '<title>%s</title>%s<style>%s\n%s\n%s</style></head><body>'
            '<header class="site"><a class="logo" href="%sindex.html"><svg class="ship" width="42" height="26" viewBox="0 0 28 17" aria-hidden="true">'
            '<path d="%s"/></svg>CARAVEL</a><span class="pill">%s</span><nav aria-label="Caravel">%s</nav></header>%s'
            '<footer class="mfoot" style="max-width:1140px;margin:0 auto;padding:18px 20px 40px;border-top:1px solid var(--raise);color:var(--dim);font-size:12px">'
            'Caravel manual for firmware %s. Caravel by bonszaimusic, based on Felucca 1.6.1. Independent of M-VAVE and Hugelton Instruments. '
            '<a href="%sprint.html">Whole manual on one page</a></footer>'
            '<script src="%ssearch-index.js"></script><script src="%ssearch.js" data-root="%s"></script>%s</body></html>'
            % (e(title if title.startswith('Caravel manual') else title + ' - Caravel manual'), VIEW_HEAD if views else '', look, tutorial_pages.CSS, CSS, up, make_site.SHIP_PATH, pill, links, inner, e(version), up, up, up, up, '<script src="%sview.js"></script>' % up if views else ''))


def search_box(placeholder='Search the manual'):
    return ('<div class="search" role="search"><input type="search" placeholder="%s" aria-label="Search the manual" autocomplete="off">'
            '<div class="hits"></div></div>' % placeholder)


def sidebar(out, chs, current=None, subs=(), cv=None):
    up = '../' * out.count('/')
    h = [search_box(), '<details open><summary>CHAPTERS</summary>']
    for g in M.GROUPS:
        h.append('<div class="grp">%s</div>' % e(g))
        for c, text, stub in chs:
            if c[2] != g:
                continue
            cls = ' cur' if current == c[1] else (' stub' if stub else '')
            dv = ' data-views="%s"' % views_attr(cv[c[1]]) if cv else ''
            h.append('<a class="%s" href="%s%s/index.html"%s><span class="n">%d</span>%s</a>' % (cls.strip(), up, c[1], dv, c[0], e(c[3])))
            if current == c[1] and subs:
                h.append('<div class="subs">' + ''.join('<a href="#%s"%s>%s</a>' % (a, ' data-views="%s"' % views_attr(v) if v is not None else '', e(t))
                                                    for t, a, v in subs) + '</div>')
    h.append('</details>')
    return ''.join(h)


def summary_of(text, c):
    m = M.SUMMARY.search(text)
    return ' '.join(m.group(1).split()) if m else c[4]


def chapter_page(k, chs, version, pre):
    c, text, stub = chs[k]
    out = out_path(M.chapter_file(c))
    cv = chapter_views(chs)
    vs = {}
    body, heads, _ = render(text, Page(M.chapter_file(c), out), general=cv[c[1]], views_out=vs)
    subs = [(t, a, vs.get(a)) for lv, t, a in heads if lv == 2]
    shown = set().union(*[vs[a] for lv, t, a in heads if lv == 2 and a in vs]) if subs else set(VIEWS)
    note = ''
    for v in VIEWS:
        if v not in shown:                     # the button has no page in this view, or its page is not described yet
            note += '<p class="vempty" data-empty="%s">%s <a href="#" data-view-set="any">Show all pages</a></p>' % (
                v, 'The pages of this button in this view are not described yet.' if v in cv[c[1]] else
                'This button has no page in this view.')
    body = body.replace('</h1>', '</h1>' + note, 1)
    lede = '<p class="lede">%s</p>' % e(summary_of(text, c))
    body = body.replace('</h1>', '</h1>' + lede, 1)
    up = '../'

    def card(j, cls, label):
        if j < 0 or j >= len(chs):
            return '<div></div>'
        cc = chs[j][0]
        return '<a class="%s" href="%s%s/index.html"><small>%s</small><b>%d · %s</b></a>' % (cls, up, cc[1], label, cc[0], e(cc[3]))
    body += '<p class="covers">This chapter covers Caravel firmware %s.</p>' % e(version)
    body += '<div class="pager">%s%s</div>' % (card(k - 1, 'pv', 'Previous'), card(k + 1, 'nx', 'Next'))
    return out, shell('%d %s' % (c[0], c[3]), body, out, version, pre, sidebar(out, chs, c[1], subs, cv))


def screen_page(src, chs, version, pre):
    out = out_path(src)
    body, _, _ = render(src.read_text(), Page(src, out))
    crumbs = '<p class="crumbs"><a href="../index.html">SCREEN REFERENCE</a></p>' if src.name != 'README.md' else ''
    m = re.search(r'^# (.+)$', src.read_text(), re.M)
    return out, shell(m.group(1) if m else src.stem, crumbs + body, out, version, pre,
                      sidebar(out, chs, 'screens'))


def landing(chs, version, pre, commit):
    src = DOCS / 'README.md'
    out = 'index.html'
    text = src.read_text()
    intro = text[:text.index('## Chapters')]
    intro_html, _, _ = render(intro, Page(src, out), number_h1=False)
    intro_html = re.sub(r'<h1 id="top">.*?</h1>', '', intro_html)
    badge = '<span class="badge">FIRMWARE %s</span>' % e(version)
    if pre:
        badge += ' <span class="badge pre">LOCAL PREVIEW · %s</span>' % e(commit)
    hero = ('<section class="hero2"><div><div class="eyebrow">THE MANUAL</div><h1>Caravel manual</h1>%s'
            '<div style="margin-top:12px">%s</div>%s<div class="actions"><a class="btn primary" href="overview/index.html">Start with chapter 1</a>'
            '<a class="btn" href="print.html">Print or PDF</a></div></div>'
            '<div><img class="shot" style="width:100%%;max-width:320px;margin:auto" src="img/home-tracks.png" alt="The HOME page of Caravel"></div></section>'
            % (intro_html, badge, search_box('Search, e.g. EUCLID, loop, save')))
    groups, cv = [], chapter_views(chs)
    for g in M.GROUPS:
        tiles = []
        for c, t, stub in chs:
            if c[2] != g:
                continue
            n = len([h for h in M.headings(t) if h[1] == 2 and not h[2].endswith('Screens of this chapter')])
            st = 'not written yet' if stub else '%d section%s' % (n, '' if n == 1 else 's')
            tiles.append('<a class="tile%s" href="%s/index.html" data-views="%s"><h3><span class="cn">%d</span>%s</h3><p>%s</p><span class="st">%s</span></a>'
                         % (' stub' if stub else '', c[1], views_attr(cv[c[1]]), c[0], e(c[3]), e(summary_of(t, c)), st))
        groups.append('<h2 class="grouph">%s</h2><div class="tiles">%s</div>' % (e(g), ''.join(tiles)))
    body = hero + ''.join(groups)
    return out, shell('Caravel manual', body, out, version, pre)


def print_page(chs, version, pre):
    out = 'print.html'
    secs = []
    for c, text, stub in chs:
        src = M.chapter_file(c)
        body, _, _ = render(text, Page(src, out))
        # anchors become unique per chapter on the one page
        body = re.sub(r'id="([^"]+)"', lambda m: 'id="%s--%s"' % (c[1], m.group(1)), body)
        body = re.sub(r'href="%s/index\.html#([^"]+)"' % re.escape(c[1]), lambda m: 'href="#%s--%s"' % (c[1], m.group(1)), body)
        body = re.sub(r'href="#(?!%s--)([^"]+)"' % re.escape(c[1]), lambda m: 'href="#%s--%s"' % (c[1], m.group(1)), body)
        body = re.sub(r'href="([a-z0-9-]+)/index\.html(?:#([^"]+))?"',
                      lambda m: 'href="#%s--%s"' % (m.group(1), m.group(2) or 'top') if m.group(1) in [x[0][1] for x in chs] else m.group(0), body)
        secs.append('<section>%s</section>' % body)
    toc = ''.join('<li><a href="#%s--top">%d %s</a></li>' % (c[1], c[0], e(c[3])) for c, _, _ in chs)
    head = ('<section><h1 id="manual-top">Caravel manual</h1><p class="lede">For firmware %s.</p>'
            '<div class="toc"><b>Chapters</b><ol style="list-style:none;padding:0">%s</ol></div>'
            '</section>' % (e(version), toc))
    return out, shell('Caravel manual (all chapters)', head + ''.join(secs), out, version, pre, views=False)


def search_index(chs):
    idx, cv = [], chapter_views(chs)
    for c, text, stub in chs:
        name = '%d %s' % (c[0], c[3])
        vs = {}
        render(text, Page(M.chapter_file(c), out_path(M.chapter_file(c))), general=cv[c[1]], views_out=vs)
        for title, a, part in parts(text):
            if title.endswith('Screens of this chapter'):
                continue
            idx.append({'k': 'c', 't': title or name, 'c': name, 'u': '%s/index.html%s' % (c[1], '#' + a if a else ''),
                        'x': plain(part)[:1200], 'v': sorted(vs.get(a, cv[c[1]]))})
    return 'window.MANUAL_INDEX=' + json.dumps(idx, ensure_ascii=False, separators=(',', ':')) + ';\n'


def build(out_dir, pre=True):
    version = released_version()
    try:
        commit = subprocess.check_output(['git', '-C', str(ROOT), 'rev-parse', '--short', 'HEAD'], text=True).strip()
        if subprocess.run(['git', '-C', str(ROOT), 'diff', '--quiet', 'HEAD', '--', 'docs/manual']).returncode:
            commit += '+changes'
    except (OSError, subprocess.CalledProcessError):
        commit = 'unknown'
    chs = chapters()
    if out_dir.exists():
        shutil.rmtree(out_dir)
    pages = [landing(chs, version, pre, commit), print_page(chs, version, pre)]
    pages += [chapter_page(k, chs, version, pre) for k in range(len(chs))]
    # (the screen reference, docs/manual/screens/, is the gate's data for the maintainers: not part of the site or the PDF)
    for rel, doc in pages:
        f = out_dir / rel
        f.parent.mkdir(parents=True, exist_ok=True)
        f.write_text(doc)
    shutil.copytree(DOCS / 'img', out_dir / 'img')
    (out_dir / 'search-index.js').write_text(search_index(chs))
    (out_dir / 'search.js').write_text(SEARCH_JS)
    (out_dir / 'view.js').write_text(VIEW_JS)
    return len(pages)


def pdf(out_dir):
    target = out_dir / 'caravel-manual.pdf'
    subprocess.run([CHROME, '--headless=new', '--disable-gpu', '--no-pdf-header-footer', '--print-to-pdf=%s' % target,
                    (out_dir / 'print.html').resolve().as_uri()], check=True, capture_output=True)
    return target


def check(out_dir):
    """every local link and anchor inside out_dir resolves; links leaving it (the rest of the site) are only counted"""
    bad, outside = [], set()
    ids = {}
    for f in out_dir.rglob('*.html'):
        ids[f.resolve()] = set(re.findall(r'\sid="([^"]+)"', f.read_text()))
    for f in out_dir.rglob('*.html'):
        for ref in re.findall(r'(?:href|src)="([^"]+)"', f.read_text()):
            if re.match(r'[a-z]+:', ref):
                continue
            path, _, frag = html.unescape(ref).partition('#')
            target = (f.parent / path).resolve() if path else f.resolve()
            if out_dir.resolve() not in target.parents and target != out_dir.resolve():
                outside.add(path)
                continue
            if target.is_dir():
                target = target / 'index.html'
            if not target.exists():
                bad.append('%s: %s does not exist' % (f.relative_to(out_dir), ref))
            elif frag and frag not in ids.get(target, set()):
                bad.append('%s: no anchor #%s in %s' % (f.relative_to(out_dir), frag, target.relative_to(out_dir.resolve())))
    return bad, sorted(outside)


def check_views(out_dir):
    """the view switch: every data-views names known views; a ### never shows where its ## is hidden; every chapter has
    something in each view or says it has nothing; the sections' views on the chapter pages (from their Where lines) are the
    ones the index gives them (tools/manual.py, from the page map of the firmware); sidebar and tiles agree with the chapters"""
    bad, chs = [], chapters()
    cv = chapter_views(chs)
    idx = (out_dir / 'index' / 'index.html').read_text()
    want = {}
    for v, href in re.findall(r'<li data-views="([a-z -]*)">[^<]*\u2014 section: <a href="\.\./([^"]+)"', idx):
        want[href] = set(v.split())
    if not want:
        bad.append('index: no section entries with views')
    for f in sorted(out_dir.rglob('*.html')):
        doc, rel = f.read_text(), f.relative_to(out_dir).as_posix()
        for v in re.findall(r'data-views="([^"]*)"', doc):
            if not v.split() or set(v.split()) - set(VIEWS):
                bad.append('%s: data-views="%s"' % (rel, v))
        if rel == 'print.html':
            if 'data-view-set' in doc or 'caravel-manual-view' in doc:
                bad.append('print.html: the PDF page must not be filtered')
            continue
        if 'data-view-set="play-lean"' not in doc:
            bad.append('%s: no view switch' % rel)
        key = rel.split('/')[0]
        if key not in cv or rel != key + '/index.html':
            continue
        for k, x in cv.items():                                           # the sidebar
            m = re.search(r'href="\.\./%s/index\.html" data-views="([^"]*)"' % re.escape(k), doc)
            if not m or set(m.group(1).split()) != x:
                bad.append('%s: sidebar views of %s' % (rel, k))
        secs = re.findall(r'<div class="sec" data-views="([^"]*)">\s*<h([23]) id="([^"]+)"', doc)
        top = None
        for v, lv, a in secs:
            v = set(v.split())
            if lv == '2':
                top = v
                w = want.get('%s/index.html#%s' % (key, a))
                if w is not None and w != v:
                    bad.append('%s#%s: views %s on the page, %s in the index' % (rel, a, sorted(v), sorted(w)))
            elif top is not None and not v <= top:
                bad.append('%s#%s: a ### shown where its ## is hidden' % (rel, a))
        none = set(re.findall(r'class="vempty" data-empty="([^"]*)"', doc))
        for view in VIEWS:
            has = any(view in v.split() for v, lv, a in secs)
            if has == (view in none) and (secs or view in none):
                bad.append('%s: view %s %s' % (rel, view, 'says empty but has sections' if has else 'is empty without a notice'))
    land = (out_dir / 'index.html').read_text()
    for k, x in cv.items():
        m = re.search(r'href="%s/index\.html" data-views="([^"]*)"' % re.escape(k), land)
        if not m or set(m.group(1).split()) != x:
            bad.append('index.html: tile views of %s' % k)
    return bad


def main():
    ap = argparse.ArgumentParser(description=__doc__.split('\n')[0])
    ap.add_argument('--out', default=str(ROOT / 'build/manual-site/manual'))
    ap.add_argument('--release', action='store_true', help='no preview label (for a published site)')
    ap.add_argument('--pdf', action='store_true')
    ap.add_argument('--check', action='store_true')
    a = ap.parse_args()
    out = Path(a.out)
    n = build(out, pre=not a.release)
    print('manual site: %d pages in %s' % (n, out))
    if a.pdf:
        print('manual site: PDF %s' % pdf(out))
    if a.check:
        bad, outside = check(out)
        vbad = check_views(out)
        for b in vbad:
            print('  - view switch: ' + b)
        print('manual site: view switch %s' % ('FAILED' if vbad else 'OK'))
        for b in bad:
            print('  - ' + b)
        print('manual site: links %s (%d links lead to the rest of the site: %s)'
              % ('FAILED' if bad else 'OK', len(outside), ', '.join(outside)))
        return 1 if bad or vbad else 0
    return 0


if __name__ == '__main__':
    sys.exit(main())

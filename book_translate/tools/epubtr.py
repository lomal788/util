#!/usr/bin/env python3
"""epubtr - 범용 EPUB 번역 도구 (파이썬 표준 라이브러리만 사용).

원본 EPUB의 구조(파일·태그·스타일·id·링크)는 한 글자도 건드리지 않고,
문단 같은 "말단 블록"의 안쪽 텍스트만 번역문으로 바꿔 끼운다.

  init   EPUB을 풀고 번역 단위(세그먼트)를 뽑아 프로젝트를 만든다
  status 파일별 번역 진행률
  check  번역 파일 검증 (자리표시 태그, 누락, 영어 잔존, 용어집 일관성)
  build  번역을 적용해 EPUB을 만든다 (--bilingual 이면 원문+번역 대역판)

자세한 사용법은 같은 폴더의 README.md 참고.
"""
import argparse
import html
import json
import os
import posixpath
import re
import shutil
import sys
import zipfile
from html.parser import HTMLParser

TOOLS_DIR = os.path.dirname(os.path.abspath(__file__))

# 번역 단위가 될 수 있는 블록 태그. 이 중 "다른 블록을 품지 않은" 것만 세그먼트가 된다.
HTML_BLOCKS = {
    'p', 'h1', 'h2', 'h3', 'h4', 'h5', 'h6', 'li', 'dt', 'dd', 'td', 'th',
    'caption', 'figcaption', 'blockquote', 'div', 'title', 'pre', 'section',
    'article', 'aside', 'header', 'footer', 'nav', 'figure', 'table', 'tr',
    'tbody', 'thead', 'tfoot', 'ul', 'ol', 'dl', 'body', 'head', 'html',
    'summary', 'details', 'address',
}
NCX_BLOCKS = {'text'}
OPF_BLOCKS = {'dc:title', 'dc:description', 'dc:subject'}
VOID = {'br', 'img', 'hr', 'input', 'meta', 'link', 'wbr', 'source', 'col',
        'area', 'base', 'embed', 'param', 'track'}

LETTER = re.compile(r'[^\W\d_]', re.UNICODE)
TOKEN = re.compile(r'(<!--.*?-->|<[^>]+>)', re.S)
PLACEHOLDER = re.compile(r'</?g\d+>|<x\d+/>')
SEG_HEAD = re.compile(r'^@@\s+(\d+)\s*$')


# ---------------------------------------------------------------- 공통 유틸

def read_text(path):
    with open(path, 'r', encoding='utf-8-sig', newline='') as f:
        return f.read()


def write_text(path, text):
    os.makedirs(os.path.dirname(path) or '.', exist_ok=True)
    with open(path, 'w', encoding='utf-8', newline='') as f:
        f.write(text)


def load_json(path):
    with open(path, 'r', encoding='utf-8') as f:
        return json.load(f)


def save_json(path, obj):
    os.makedirs(os.path.dirname(path) or '.', exist_ok=True)
    with open(path, 'w', encoding='utf-8') as f:
        json.dump(obj, f, ensure_ascii=False, indent=1)


def word_count(text):
    return len(re.findall(r"[A-Za-z0-9’'-]+", text))


def has_letters(raw_inner):
    return bool(LETTER.search(html.unescape(re.sub(r'<[^>]+>', ' ', raw_inner))))


# ---------------------------------------------------------------- 블록 스캐너

class BlockScanner(HTMLParser):
    """원문 문자열에서 말단 블록의 위치(문자 오프셋)를 찾는다."""

    def __init__(self, raw, blocks):
        super().__init__(convert_charrefs=True)
        self.raw = raw
        self.blocks = blocks
        self.line_starts = [0] + [m.end() for m in re.finditer('\n', raw)]
        self.stack = []   # dict(tag, outer_start, inner_start, has_block)
        self.found = []   # dict(tag, outer_start, inner_start, inner_end, outer_end)

    def _off(self):
        line, col = self.getpos()
        return self.line_starts[line - 1] + col

    def handle_starttag(self, tag, attrs):
        if tag in VOID:
            return
        s = self._off()
        e = s + len(self.get_starttag_text())
        if tag in self.blocks:
            for el in self.stack:
                el['has_block'] = True
        self.stack.append({'tag': tag, 'outer_start': s, 'inner_start': e, 'has_block': False})

    def handle_startendtag(self, tag, attrs):
        pass  # <div ... /> 같은 빈 태그는 번역할 내용이 없다

    def handle_endtag(self, tag):
        s = self._off()
        e = self.raw.index('>', s) + 1
        # 짝이 맞는 여는 태그까지 되감기 (깨진 HTML에도 관대하게)
        idx = None
        for i in range(len(self.stack) - 1, -1, -1):
            if self.stack[i]['tag'] == tag:
                idx = i
                break
        if idx is None:
            return
        el = self.stack[idx]
        del self.stack[idx:]
        if tag in self.blocks and not el['has_block']:
            self.found.append({'tag': tag, 'outer_start': el['outer_start'],
                               'inner_start': el['inner_start'], 'inner_end': s,
                               'outer_end': e})


def split_inline(inner_raw, keep_ws=False):
    """블록 안쪽 원문을 (prefix, core_tokens, suffix)로 나누고 자리표시 텍스트를 만든다.

    블록 전체를 감싼 래퍼 태그(<span ...>본문</span>)는 벗겨서 prefix/suffix에 두고,
    중간에 남는 인라인 태그는 <g1>..</g1>, <x2/> 같은 짧은 자리표시로 바꾼다.
    """
    toks = [t for t in TOKEN.split(inner_raw) if t != '']

    def tag_info(t):
        if t.startswith('<!--'):
            return ('comment', None)
        m = re.match(r'<\s*(/?)\s*([^\s/>]+)', t)
        if not m:
            return ('text', None)
        name = m.group(2).lower()
        if m.group(1):
            return ('end', name)
        if t.rstrip().endswith('/>') or name in VOID:
            return ('void', name)
        return ('start', name)

    def is_tag(t):
        return t.startswith('<') and TOKEN.fullmatch(t) is not None

    prefix, suffix = '', ''
    while True:
        # 가장자리 공백 텍스트 떼기
        while toks and not is_tag(toks[0]) and toks[0].strip() == '':
            prefix += toks.pop(0)
        while toks and not is_tag(toks[-1]) and toks[-1].strip() == '':
            suffix = toks.pop() + suffix
        if len(toks) < 2 or not is_tag(toks[0]):
            break
        kind, name = tag_info(toks[0])
        if kind != 'start':
            break
        # 첫 여는 태그의 짝이 맨 끝 토큰인지 확인
        depth, match = 0, None
        for i, t in enumerate(toks):
            if not is_tag(t):
                continue
            k, n = tag_info(t)
            if n != name:
                continue
            if k == 'start':
                depth += 1
            elif k == 'end':
                depth -= 1
                if depth == 0:
                    match = i
                    break
        if match != len(toks) - 1:
            break
        prefix += toks.pop(0)
        suffix = toks.pop() + suffix

    # 자리표시 만들기
    tags, out, stack, n = {}, [], [], 0
    for t in toks:
        if not is_tag(t):
            txt = html.unescape(t)
            out.append(txt if keep_ws else re.sub(r'\s+', ' ', txt))
            continue
        kind, name = tag_info(t)
        if kind == 'start':
            n += 1
            key = 'g%d' % n
            tags[key] = [t, None]
            stack.append((name, key))
            out.append('<%s>' % key)
        elif kind == 'end' and stack and stack[-1][0] == name:
            _, key = stack.pop()
            tags[key][1] = t
            out.append('</%s>' % key)
        else:
            n += 1
            key = 'x%d' % n
            tags[key] = [t]
            out.append('<%s/>' % key)
    # 닫히지 않은 여는 태그는 단독 자리표시로 강등
    for _, key in stack:
        raw_open = tags[key][0]
        tags['x' + key[1:]] = [raw_open]
        del tags[key]
        out = [('<x%s/>' % key[1:]) if o == '<%s>' % key else o for o in out]
    src = ''.join(out)
    if not keep_ws:
        src = src.strip()
    core_start = len(prefix)
    core_end = len(inner_raw) - len(suffix)
    return core_start, core_end, src, tags


# ---------------------------------------------------------------- EPUB 읽기

def find_opf(root):
    container = read_text(os.path.join(root, 'META-INF', 'container.xml'))
    m = re.search(r'full-path="([^"]+)"', container)
    return m.group(1)


def parse_opf(root, opf_rel):
    opf = read_text(os.path.join(root, opf_rel))
    base = posixpath.dirname(opf_rel)
    items = {}
    for m in re.finditer(r'<(?:\w+:)?item\b[^>]*>', opf):
        tag = m.group(0)
        a = dict(re.findall(r'([\w:-]+)="([^"]*)"', tag))
        if 'href' in a and 'id' in a:
            href = html.unescape(a['href']).split('#')[0]
            from urllib.parse import unquote
            items[a['id']] = (posixpath.normpath(posixpath.join(base, unquote(href))),
                              a.get('media-type', ''))
    spine = re.findall(r'<(?:\w+:)?itemref\b[^>]*idref="([^"]+)"', opf)
    return items, spine


def content_files(root):
    """(상대경로, 종류) 목록을 읽는 순서대로. 종류: html / ncx / opf"""
    opf_rel = find_opf(root)
    items, spine = parse_opf(root, opf_rel)
    out, seen = [], set()
    for idref in spine:
        if idref in items:
            p, mt = items[idref]
            if p not in seen:
                out.append((p, 'html'))
                seen.add(p)
    for p, mt in items.values():
        if p in seen:
            continue
        if mt in ('application/xhtml+xml', 'text/html'):
            out.append((p, 'html'))
            seen.add(p)
        elif mt == 'application/x-dtbncx+xml':
            out.append((p, 'ncx'))
            seen.add(p)
    out.append((opf_rel, 'opf'))
    return out


def scan_file(raw, kind):
    blocks = {'html': HTML_BLOCKS, 'ncx': NCX_BLOCKS, 'opf': OPF_BLOCKS}[kind]
    sc = BlockScanner(raw, blocks)
    sc.feed(raw)
    sc.close()
    segs = []
    for b in sorted(sc.found, key=lambda b: b['inner_start']):
        inner = raw[b['inner_start']:b['inner_end']]
        if not has_letters(inner):
            continue
        cs, ce, src, tags = split_inline(inner, keep_ws=(b['tag'] == 'pre'))
        if not src.strip():
            continue
        segs.append({
            'n': len(segs) + 1, 'tag': b['tag'],
            'outer': [b['outer_start'], b['outer_end']],
            'core': [b['inner_start'] + cs, b['inner_start'] + ce],
            'src': src, 'tags': tags,
        })
    # 세그먼트 밖에 남은 글자(번역 누락 후보) 찾기
    orphans = []
    if kind == 'html':
        body = re.search(r'<body\b', raw)
        pos = body.start() if body else 0
        rest = raw[pos:]
        cuts = sorted((s['core'][0] - pos, s['core'][1] - pos) for s in segs if s['core'][0] >= pos)
        pieces, last = [], 0
        for a, b in cuts:
            pieces.append(rest[last:a])
            last = b
        pieces.append(rest[last:])
        leftover = html.unescape(re.sub(r'<[^>]+>', ' ', ' '.join(pieces)))
        leftover = re.sub(r'\s+', ' ', leftover).strip()
        if LETTER.search(leftover):
            orphans.append(leftover[:200])
    return segs, orphans


# ---------------------------------------------------------------- 텍스트 형식

def seg_file_key(idx, relpath):
    name = re.sub(r'[^\w.-]+', '_', posixpath.basename(relpath))
    return '%03d_%s' % (idx, name)


def write_seg_text(path, relpath, segs, field='src', header=None):
    lines = ['# file: %s' % relpath]
    if header:
        lines += ['# ' + h for h in header]
    lines.append('')
    for s in segs:
        lines.append('@@ %d' % s['n'])
        lines.append(s[field])
        lines.append('')
    write_text(path, '\n'.join(lines))


def read_seg_text(path):
    """'@@ 번호' 줄로 나뉜 텍스트를 {번호: 텍스트}로 읽는다."""
    result, cur, buf = {}, None, []
    for line in read_text(path).splitlines():
        m = SEG_HEAD.match(line)
        if m:
            if cur is not None:
                result[cur] = '\n'.join(buf).strip()
            cur, buf = int(m.group(1)), []
        elif cur is not None:
            buf.append(line)
    if cur is not None:
        result[cur] = '\n'.join(buf).strip()
    return result


# ---------------------------------------------------------------- 프로젝트

class Project:
    def __init__(self, path):
        self.path = os.path.abspath(path)
        self.cfg = load_json(os.path.join(self.path, 'project.json'))

    def p(self, *a):
        return os.path.join(self.path, *a)

    def files(self):
        return self.cfg['files']

    def segs(self, f):
        return load_json(self.p('segments', f['key'] + '.json'))

    def tr(self, f):
        path = self.p('tr', f['key'] + '.txt')
        return read_seg_text(path) if os.path.exists(path) else {}

    def glossary(self):
        path = self.p('glossary.tsv')
        out = []
        if not os.path.exists(path):
            return out
        for line in read_text(path).splitlines():
            if not line.strip() or line.startswith('#'):
                continue
            parts = line.split('\t')
            if len(parts) >= 2 and parts[0].strip() and parts[1].strip():
                out.append((parts[0].strip(), [k.strip() for k in parts[1].split('|')],
                            parts[2].strip() if len(parts) > 2 else ''))
        return out


def cmd_init(a):
    proj = os.path.abspath(a.project)
    if os.path.exists(os.path.join(proj, 'project.json')) and not a.force:
        sys.exit('이미 프로젝트가 있습니다: %s (덮어쓰려면 --force, 번역 파일 tr/ 은 보존됨)' % proj)
    src_dir = os.path.join(proj, 'source')
    if os.path.exists(src_dir):
        shutil.rmtree(src_dir)
    with zipfile.ZipFile(a.epub) as z:
        for info in z.infolist():
            target = os.path.normpath(os.path.join(src_dir, info.filename))
            if not target.startswith(os.path.normpath(src_dir) + os.sep):
                sys.exit('위험한 경로가 포함된 EPUB: %s' % info.filename)
        z.extractall(src_dir)
    files, total_w, total_s = [], 0, 0
    for i, (rel, kind) in enumerate(content_files(src_dir)):
        raw = read_text(os.path.join(src_dir, rel))
        segs, orphans = scan_file(raw, kind)
        key = seg_file_key(i, rel)
        save_json(os.path.join(proj, 'segments', key + '.json'), segs)
        write_seg_text(os.path.join(proj, 'src', key + '.txt'), rel, segs)
        w = sum(word_count(s['src']) for s in segs)
        total_w += w
        total_s += len(segs)
        files.append({'key': key, 'path': rel, 'kind': kind, 'segments': len(segs), 'words': w})
        for o in orphans:
            print('[주의] %s: 세그먼트 밖 텍스트 -> %s' % (rel, o))
    cfg = {'epub': os.path.abspath(a.epub), 'target_lang': a.lang, 'files': files}
    save_json(os.path.join(proj, 'project.json'), cfg)
    os.makedirs(os.path.join(proj, 'tr'), exist_ok=True)
    print('프로젝트 생성: %s' % proj)
    print('파일 %d개, 세그먼트 %d개, 단어 %d개' % (len(files), total_s, total_w))


def cmd_status(a):
    pr = Project(a.project)
    tw = dw = ts = ds = 0
    print('%-28s %8s %10s %7s' % ('파일', '세그먼트', '단어', '진행'))
    for f in pr.files():
        segs = pr.segs(f)
        tr = pr.tr(f)
        done = [s for s in segs if tr.get(s['n'], '').strip()]
        w = sum(word_count(s['src']) for s in segs)
        dwc = sum(word_count(s['src']) for s in done)
        tw += w
        dw += dwc
        ts += len(segs)
        ds += len(done)
        if not segs:
            continue
        pct = 100.0 * len(done) / len(segs)
        mark = '완료' if len(done) == len(segs) else ('%5.1f%%' % pct)
        print('%-28s %4d/%-4d %10d %7s' % (f['key'], len(done), len(segs), w, mark))
    print('-' * 58)
    print('전체: 세그먼트 %d/%d, 단어 %d/%d (%.1f%%)' % (ds, ts, dw, tw, 100.0 * dw / max(tw, 1)))


def placeholders(text):
    return sorted(PLACEHOLDER.findall(text))


def latin_ratio(text):
    letters = LETTER.findall(PLACEHOLDER.sub('', text))
    if not letters:
        return 0.0
    return sum(1 for c in letters if c.isascii()) / len(letters)


def check_project(pr, only=None):
    errors, warns = [], []
    gloss = pr.glossary()
    for f in pr.files():
        if only and not any(o in f['key'] for o in only):
            continue
        segs = {s['n']: s for s in pr.segs(f)}
        tr = pr.tr(f)
        for n in tr:
            if n not in segs:
                errors.append('%s @@%d: 원문에 없는 번호' % (f['key'], n))
        for n, t in tr.items():
            s = segs.get(n)
            if not s or not t.strip():
                continue
            loc = '%s @@%d' % (f['key'], n)
            if placeholders(s['src']) != placeholders(t):
                errors.append('%s: 자리표시 태그 불일치 원문=%s 번역=%s'
                              % (loc, placeholders(s['src']), placeholders(t)))
            if word_count(s['src']) >= 4 and latin_ratio(t) > 0.6:
                warns.append('%s: 번역되지 않은 것 같음 -> %s' % (loc, t[:80]))
            for en, kos, _ in gloss:
                if re.search(r'(?<![\w])%s(?![\w])' % re.escape(en), s['src'], re.I):
                    if not any(k in t for k in kos):
                        warns.append('%s: 용어집 "%s" -> "%s" 가 번역에 없음'
                                     % (loc, en, '|'.join(kos)))
    return errors, warns


def cmd_check(a):
    pr = Project(a.project)
    errors, warns = check_project(pr, a.only)
    for e in errors:
        print('[오류] ' + e)
    for w in warns:
        print('[경고] ' + w)
    print('오류 %d개, 경고 %d개' % (len(errors), len(warns)))
    if errors:
        sys.exit(1)


def render(seg, text):
    """번역문(자리표시 포함)을 원래 태그가 들어간 XHTML 조각으로 되돌린다."""
    out, pos = [], 0
    for m in PLACEHOLDER.finditer(text):
        out.append(html.escape(text[pos:m.start()], quote=False))
        ph = m.group(0)
        key = re.sub(r'[</>]', '', ph)
        tag = seg['tags'].get(key)
        if tag is None:
            raise ValueError('알 수 없는 자리표시 %s' % ph)
        out.append(tag[1] if ph.startswith('</') else tag[0])
        pos = m.end()
    out.append(html.escape(text[pos:], quote=False))
    return ''.join(out)


def set_html_lang(raw, lang):
    def fix(m):
        tag = m.group(0)
        tag = re.sub(r'\s(?:xml:)?lang="[^"]*"', '', tag)
        return tag[:-1].rstrip('/') + ' lang="%s" xml:lang="%s">' % (lang, lang)
    return re.sub(r'<html\b[^>]*>', fix, raw, count=1)


def cmd_build(a):
    pr = Project(a.project)
    lang = pr.cfg.get('target_lang', 'ko')
    errors, _ = check_project(pr)
    bad = set()
    for e in errors:
        m = re.match(r'(\S+) @@(\d+)', e)
        if m:
            bad.add((m.group(1), int(m.group(2))))
        print('[오류-원문 유지] ' + e)
    stage = pr.p('out', '_stage')
    if os.path.exists(stage):
        shutil.rmtree(stage)
    shutil.copytree(pr.p('source'), stage)
    applied = total = 0
    for f in pr.files():
        segs = pr.segs(f)
        tr = pr.tr(f)
        path = os.path.join(stage, f['path'])
        raw = read_text(path)
        bilingual = a.bilingual and f['kind'] == 'html'
        # 뒤에서부터 바꿔야 앞쪽 오프셋이 안 밀린다
        for s in sorted(segs, key=lambda s: -s['core'][0]):
            total += 1
            t = tr.get(s['n'], '').strip()
            if not t or (f['key'], s['n']) in bad:
                continue
            frag = render(s, t)
            applied += 1
            if bilingual and s['tag'] != 'title':
                o0, o1 = s['outer']
                c0, c1 = s['core']
                copy = raw[o0:c0] + frag + raw[c1:o1]
                copy = re.sub(r'^(<[^>]*?)\s+id="[^"]*"', r'\1', copy, count=1)
                copy = re.sub(r'^<(\w+)', r'<\1 class="epubtr-tr"', copy, count=1) \
                    if 'class="' not in copy.split('>', 1)[0] else \
                    re.sub(r'class="', 'class="epubtr-tr ', copy, count=1)
                raw = raw[:o0] + raw[o0:o1] + '\n' + copy + raw[o1:]
            else:
                raw = raw[:s['core'][0]] + frag + raw[s['core'][1]:]
        if f['kind'] == 'html' and not a.bilingual:
            raw = set_html_lang(raw, lang)
        if f['kind'] == 'opf':
            raw = re.sub(r'(<dc:language[^>]*>)[^<]*(</dc:language>)',
                         r'\g<1>%s\g<2>' % lang, raw, count=1)
        write_text(path, raw)
    # CSS 덧붙이기: tools/css/<lang>.css, (대역판이면) bilingual.css, 프로젝트 extra.css
    extra = []
    for c in [os.path.join(TOOLS_DIR, 'css', lang + '.css'),
              os.path.join(TOOLS_DIR, 'css', 'bilingual.css') if a.bilingual else None,
              pr.p('extra.css')]:
        if c and os.path.exists(c):
            extra.append('\n/* --- epubtr: %s --- */\n' % os.path.basename(c) + read_text(c))
    if extra:
        for dirpath, _, names in os.walk(stage):
            for nm in names:
                if nm.lower().endswith('.css'):
                    cp = os.path.join(dirpath, nm)
                    write_text(cp, read_text(cp) + '\n' + ''.join(extra))
    out = os.path.abspath(a.out)
    os.makedirs(os.path.dirname(out), exist_ok=True)
    with zipfile.ZipFile(out, 'w') as z:
        z.write(os.path.join(stage, 'mimetype'), 'mimetype', compress_type=zipfile.ZIP_STORED)
        for dirpath, _, names in os.walk(stage):
            for nm in sorted(names):
                full = os.path.join(dirpath, nm)
                arc = os.path.relpath(full, stage).replace(os.sep, '/')
                if arc == 'mimetype':
                    continue
                z.write(full, arc, compress_type=zipfile.ZIP_DEFLATED)
    shutil.rmtree(stage)
    print('번역 적용 %d/%d 세그먼트 -> %s' % (applied, total, out))


def cmd_show(a):
    """원문/번역을 나란히 보기 (검토용)."""
    pr = Project(a.project)
    for f in pr.files():
        if a.file not in f['key']:
            continue
        tr = pr.tr(f)
        for s in pr.segs(f):
            if a.start and s['n'] < a.start or a.end and s['n'] > a.end:
                continue
            print('@@ %d\nEN: %s\nKO: %s\n' % (s['n'], s['src'], tr.get(s['n'], '(미번역)')))


def cmd_grep(a):
    """원문이나 번역문에서 패턴을 찾아 용어가 장마다 어떻게 옮겨졌는지 비교한다."""
    pr = Project(a.project)
    rx = re.compile(a.pattern, re.I)
    hits = 0
    for f in pr.files():
        tr = pr.tr(f)
        for s in pr.segs(f):
            t = tr.get(s['n'], '')
            target = t if a.tr else s['src']
            if not rx.search(target):
                continue
            hits += 1
            if a.brief:
                m = rx.search(target)
                ctx = target[max(0, m.start() - 40):m.end() + 40]
                print('%s @@%d: …%s…' % (f['key'], s['n'], ctx))
            else:
                print('%s @@%d\nEN: %s\nKO: %s\n' % (f['key'], s['n'], s['src'], t or '(미번역)'))
    print('일치 %d개' % hits)


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    sub = ap.add_subparsers(dest='cmd', required=True)
    p = sub.add_parser('init', help='EPUB에서 번역 프로젝트 만들기')
    p.add_argument('epub')
    p.add_argument('project')
    p.add_argument('--lang', default='ko', help='번역 대상 언어 코드 (기본 ko)')
    p.add_argument('--force', action='store_true')
    p.set_defaults(fn=cmd_init)
    p = sub.add_parser('status', help='진행률')
    p.add_argument('project')
    p.set_defaults(fn=cmd_status)
    p = sub.add_parser('check', help='번역 검증')
    p.add_argument('project')
    p.add_argument('--only', nargs='*', help='파일 키 일부로 범위 제한')
    p.set_defaults(fn=cmd_check)
    p = sub.add_parser('build', help='EPUB 만들기')
    p.add_argument('project')
    p.add_argument('out')
    p.add_argument('--bilingual', action='store_true', help='원문 문단 아래 번역 문단을 붙인 대역판')
    p.set_defaults(fn=cmd_build)
    p = sub.add_parser('show', help='원문/번역 나란히 보기')
    p.add_argument('project')
    p.add_argument('file', help='파일 키 일부 (예: 002_)')
    p.add_argument('--start', type=int)
    p.add_argument('--end', type=int)
    p.set_defaults(fn=cmd_show)
    p = sub.add_parser('grep', help='원문(기본) 또는 번역문(--tr)에서 정규식 검색')
    p.add_argument('project')
    p.add_argument('pattern')
    p.add_argument('--tr', action='store_true', help='번역문에서 검색')
    p.add_argument('--brief', action='store_true', help='일치 부분 앞뒤만 출력')
    p.set_defaults(fn=cmd_grep)
    a = ap.parse_args()
    a.fn(a)


if __name__ == '__main__':
    if hasattr(sys.stdout, 'reconfigure'):
        sys.stdout.reconfigure(encoding='utf-8')
    main()

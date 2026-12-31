"""Read the bounded MS31 diagnostic from one run. Call attribute for acceptance."""
from collections import Counter, defaultdict
import re
from xml.etree import ElementTree

from attribution import Consumer, Present, Write


def records(lines, pid):
    by_key = defaultdict(dict)
    for line in lines:
        if 'MS31 ' not in line:
            continue
        kind, *args = line.split('MS31 ', 1)[1].split()
        if kind == 'consumer':
            if len(args) != 9:
                raise ValueError("Malformed consumer")
            row = Consumer(*map(int, args))
            key = row[:2]
        else:
            if kind not in ('complete', 'request', 'shown') or len(args) != (6 if kind == 'request' else 5):
                raise ValueError("Malformed presentation record")
            if int(args[0]) != pid:
                raise ValueError("Mixed presentation processes")
            key = tuple(map(int, args[1:3]))
            row = tuple(map(int, args[3:])) if kind != 'shown' else (int(args[3]), float(args[4]))
        if kind in by_key[key] or len(by_key) > 4800:
            raise ValueError("Repeated or excessive diagnostic records")
        by_key[key][kind] = row
    return dict(by_key)


def link(log, *, pid, requests, frames, labels, objects, accesses, submissions):
    """Match by observed IDs. Callback order and surface reuse are immaterial."""
    if not requests or set(accesses) != {q[1] for q in requests}:
        raise ValueError("Unexplained drawable writer or missing request")
    consumers, presents, writes = [], [], []
    for _, command, surface in requests:
        if len(labels.get(command, [])) != 1 or len(accesses.get(command, [])) != 1:
            raise ValueError("Missing or duplicate command label or surface write")
        frame, label = labels[command][0]
        m = re.fullmatch(r'Committed "MS31-(\d+)-(\d+)-(\d+)-(\d+)" with \d+ encoders?', label)
        submission, encoder, target = accesses[command][0]
        if (not m or frames.get(command) != {frame} or target != surface or encoder <= 0 or
                submissions.get((command, submission, encoder)) != 1):
            raise ValueError("Unverified GPU command or IOSurface write")
        gen, epoch, serial, resource = map(int, m.groups())
        r = log.get((gen, epoch), {})
        if set(r) != {'request', 'consumer', 'complete', 'shown'}:
            raise ValueError("Missing consumer or drawable callback")
        drawable, seconds = r['shown']
        expected = [(frame, f'MS31-{gen}-{epoch}-{serial}-{resource}'),
                    (frame, f'MS31-{gen}-{epoch}-{drawable}')]
        if objects.get(command) != expected:
            raise ValueError("Missing or conflicting Metal object labels")
        if (r['request'] != (serial, resource, drawable) or r['complete'][0] != drawable or
                r['consumer'][:4] != (gen, epoch, serial, resource)):
            raise ValueError("Resource, epoch or drawable mismatch")
        consumers.append(r['consumer'])
        presents.append(Present(pid, gen, epoch, serial, resource, drawable, seconds, r['complete'][1]))
        writes.append(Write(pid, command, submission, surface, frame, gen, epoch, drawable))
    return consumers, presents, writes


def table(path, name):
    """Resolve Instruments XML references in table scope, validating column names."""
    ids = {}
    columns = None
    for _, x in ElementTree.iterparse(path / (name+'.xml')):
        if 'id' in x.attrib:
            ids[x.get('id')] = x
        if x.tag == 'schema':
            if columns or x.get('name') != name:
                raise ValueError("Unexpected trace schema")
            columns = [c.text for c in x.findall('col/mnemonic')]
        if x.tag == 'row':
            if not columns or len(x) != len(columns):
                raise ValueError("Unexpected trace row")
            yield dict(zip(columns, (ids[y.get('ref')] if 'ref' in y.attrib else y for y in x)))
            x.clear()


def command_tables(path, pid, requests):
    commands = {q[1] for q in requests}
    labels, accesses = defaultdict(list), defaultdict(list)
    surfaces = {q[2] for q in requests}
    submissions = Counter()
    objects = defaultdict(list)
    for r in table(path, 'metal-object-label'):
        if r['pid'].text == str(pid) and r['object-type'].text == '10':
            cmd = int(r['object-id'].text)
            if cmd in commands:
                objects[cmd].append((int(r['frame-number'].text), r['label'].text))
    for r in table(path, 'metal-application-command-buffer-submissions'):
        if r['process'].get('fmt') == f'wine ({pid})' and r['cmdbuffer-id'].text:
            cmd = int(r['cmdbuffer-id'].text)
            if cmd in commands:
                labels[cmd].append((int(r['frame-number'].text), r['event-label'].get('fmt','')))
    for r in table(path, 'metal-io-surface-access'):
        if r['pid'].text != str(pid):
            continue
        cmd = int(r['cmdbuffer-id'].text)
        if cmd in commands or (r['access-type'].text == '1' and int(r['surface-id'].text) in surfaces):
            if [r[k].text for k in ('width','height','pixel-format','access-type')] != ['1920','1080','ARGB','1']:
                raise ValueError("Unexpected drawable access")
            accesses[cmd].append(tuple(int(r[k].text) for k in ('gpu-submission-id','encoder-id','surface-id')))
    for r in table(path, 'metal-gpu-submission-to-command-buffer-id'):
        if r['pid'].text == str(pid) and r['cmdbuffer-id'].text and int(r['cmdbuffer-id'].text) in commands:
            submissions[tuple(int(r[k].text) for k in ('cmdbuffer-id','gpu-submission-id','encoder-id'))] += 1
    return dict(labels=labels, objects=objects, accesses=accesses, submissions=submissions)

"""Export only this homework's stored user/assistant dialogue, not system prompts.

Input must be the current thread's authorized JSONL session. No upload is made.
Assistant tool-call arguments are included, but tool results and private reasoning
are excluded. Coverage is stated explicitly in the exported header.
"""
import json
from pathlib import Path
import sys

source=Path(sys.argv[1])
target=Path(__file__).resolve().parents[1]/'ai'/'homework-2-dialog.md'
started=False
messages=0
calls=0
with source.open(encoding='utf-8') as f, target.open('w',encoding='utf-8') as out:
    out.write('# Αποθηκευμένος διάλογος Homework 2\n\n'
              'Ακριβής εξαγωγή των αποθηκευμένων μηνυμάτων χρήστη και απαντήσεων, '
              'από το αίτημα για τη δεύτερη εργασία στις 11/12/2026 μέχρι την εξαγωγή. '
              'Περιλαμβάνει τις κλήσεις εργαλείων του βοηθού ως τεχνικό παράρτημα. '
              'Δεν περιλαμβάνει κρυφό συλλογισμό, οδηγίες συστήματος ή αποτελέσματα εργαλείων. '
              'Δεν ανακατασκευάζει περιεχόμενο που τυχόν λείπει από το αρχείο συνεδρίας. '
              'Συνημμένες εικόνες αναφέρονται χωρίς αντιγραφή των δυαδικών δεδομένων τους.\n\n')
    for line in f:
        record=json.loads(line)
        if record.get('type')!='response_item':continue
        v=record.get('payload',{})
        role=v.get('role')
        content=v.get('content',[])
        texts=[c.get('text','') for c in content if c.get('type') in ('input_text','output_text','text')]
        text='\n'.join(texts)
        if role=='user' and 'δες την 2η εργασια' in text.lower():started=True
        if not started:continue
        stamp=record.get('timestamp','')
        if v.get('type') in ('function_call','custom_tool_call'):
            name=v.get('name','tool')
            arguments=v.get('arguments',v.get('input',''))
            if not isinstance(arguments,str):arguments=json.dumps(arguments,ensure_ascii=False)
            out.write(f'### {stamp} — assistant, εργαλείο {name}\n\n````text\n{arguments}\n````\n\n')
            calls+=1
        elif role in ('user','assistant') and v.get('channel') not in ('analysis','summary'):
            if not text and not content:continue
            out.write(f'## {stamp} — {role}\n\n{text}\n\n')
            if any(c.get('type') not in ('input_text','output_text','text') for c in content):
                out.write('[Συνημμένο μη κειμενικό περιεχόμενο στην αρχική συνομιλία.]\n\n')
            messages+=1
    out.write(f'\nΜηνύματα: {messages}. Κλήσεις εργαλείων: {calls}.\n')
assert started and messages>0,'Homework starting message was not found'
print(f'Exported {messages} messages and {calls} calls to {target}')

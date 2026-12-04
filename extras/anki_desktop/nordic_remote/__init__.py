"""Optional desktop Anki add-on: key 1 reveals the question or rates Again."""
from aqt import gui_hooks, mw

def reveal_or_again():
    reviewer = mw.reviewer
    if reviewer.state == "question":
        reviewer.onEnterKey()
    elif reviewer.state == "answer":
        reviewer._answerCard(1)

def configure(state, shortcuts):
    if state != "review":
        return
    shortcuts[:] = [(key, callback) for key, callback in shortcuts if key != "1"]
    shortcuts.append(("1", reveal_or_again))

gui_hooks.state_shortcuts_will_change.append(configure)

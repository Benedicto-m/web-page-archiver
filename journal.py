import hashlib
import json
import sys
from pathlib import Path

JOURNAL = Path(__file__).parent / "journal.jsonl"
GENESE = "0" * 64


def _hash(entree):
    """SHA-256 de l'entrée (sans son champ 'hash'), en JSON canonique."""
    corps = {k: v for k, v in entree.items() if k != "hash"}
    texte = json.dumps(corps, sort_keys=True, separators=(",", ":"), ensure_ascii=False)
    return hashlib.sha256(texte.encode("utf-8")).hexdigest()


def _lire():
    if not JOURNAL.exists():
        return []
    with open(JOURNAL, encoding="utf-8") as f:
        return [json.loads(l) for l in f if l.strip()]


def ajouter(entree):
    lignes = _lire()
    entree = {**entree,
              "seq": len(lignes) + 1,
              "prev": lignes[-1]["hash"] if lignes else GENESE}
    entree["hash"] = _hash(entree)
    with open(JOURNAL, "a", encoding="utf-8", newline="\n") as f:
        f.write(json.dumps(entree, sort_keys=True, ensure_ascii=False) + "\n")
    return entree


def verifier():
    prev = GENESE
    for i, e in enumerate(_lire(), start=1):
        if e.get("seq") != i:
            return False, f"ligne {i} : numéro de séquence incohérent"
        if e.get("prev") != prev:
            return False, f"ligne {i} : le lien avec la ligne précédente est cassé"
        if e.get("hash") != _hash(e):
            return False, f"ligne {i} : contenu modifié"
        prev = e["hash"]
    return True, f"journal intact ({i if _lire() else 0} entrées)"


if __name__ == "__main__":
    if len(sys.argv) > 1 and sys.argv[1] == "verify":
        ok, msg = verifier()
        print(("OK : " if ok else "ALTÉRÉ : ") + msg)
        sys.exit(0 if ok else 1)
    print("usage : python journal.py verify")
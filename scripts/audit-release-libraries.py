#!/usr/bin/env python3
"""Audit installed Debian ARMHF libraries against the approved v1.0 manifest."""
import hashlib, pathlib, subprocess, shutil, json, sys
root = pathlib.Path(__file__).resolve().parent.parent
out = root / "release-audit"
out.mkdir(exist_ok=True)
licenses = out / "licenses"
sources = out / "sources"
licenses.mkdir(exist_ok=True)
sources.mkdir(exist_ok=True)
def run(*args):
    return subprocess.check_output(args, text=True).strip()
def sha(p):
    return hashlib.sha256(p.read_bytes()).hexdigest()
expected = {}
for line in (root / "release/v1.0-binaries.sha256").read_text().splitlines():
    digest, path = line.split("  ", 1)
    if "/libs/" in path:
        expected[pathlib.Path(path).name] = digest
index = {}
for pkg in run("dpkg-query","-W","-f=${binary:Package}\\n").splitlines():
    if not pkg.endswith(":armhf"):
        continue
    for name in run("dpkg-query","-L",pkg).splitlines():
        p = pathlib.Path(name)
        if p.name in expected and p.is_file():
            index.setdefault(p.name, []).append((pkg,p))
records, errors, done = [], [], set()
for name, digest in sorted(expected.items()):
    candidates = index.get(name, [])
    match = next(((pkg,p) for pkg,p in candidates if sha(p)==digest), None)
    if not match:
        errors.append({"library":name,"expected":digest,"candidates":[{"package":pkg,"sha256":sha(p)} for pkg,p in candidates]})
        continue
    pkg,p = match
    version, source, source_version = run("dpkg-query","-W","-f=${Version}\\t${source:Package}\\t${source:Version}",pkg).split("\t")
    records.append(dict(library=name,sha256=digest,package=pkg,version=version,source=source,source_version=source_version))
    if pkg not in done:
        done.add(pkg)
        notice = pathlib.Path("/usr/share/doc") / pkg.split(":")[0] / "copyright"
        if notice.is_file():
            shutil.copyfile(notice,licenses/(pkg.replace(":","_")+".copyright"))
        else:
            errors.append({"package":pkg,"error":"copyright missing"})
        for license_file in pathlib.Path("/usr/share/common-licenses").glob("*"):
            if license_file.is_file():
                shutil.copyfile(license_file,licenses/license_file.name)
for source, version in sorted({(r["source"],r["source_version"]) for r in records}):
    target = sources / (source+"_"+version.replace(":","_"))
    target.mkdir(exist_ok=True)
    try:
        subprocess.run(["apt-get","source","--download-only",source+"="+version],cwd=target,check=True)
        if not list(target.glob("*.dsc")):
            raise RuntimeError("missing dsc")
    except Exception as e:
        errors.append({"source":source,"version":version,"error":str(e)})
(out/"manifest.json").write_text(json.dumps({"matched":records,"errors":errors},indent=2)+"\n")
with (out/"THIRD-PARTY-LICENSES.txt").open("w") as f:
    f.write("Debian package copyright notices for hash-matched ARMHF libraries. See manifest.json.\n")
    for p in sorted(licenses.glob("*.copyright")):
        f.write("\n==== "+p.name+" ====\n"+p.read_text(errors="replace")+"\n")
(out/"SHA256SUMS.txt").write_text("".join(sha(p)+"  "+str(p.relative_to(out))+"\n" for p in sorted(out.rglob("*")) if p.is_file() and p.name!="SHA256SUMS.txt"))
print(f"Matched {len(records)}/{len(expected)} libraries; {len(errors)} issues")
sys.exit(bool(errors))

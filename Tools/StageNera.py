"""Copy reviewed Nera runtime packages into an isolated Mac cook only."""
import shutil
import sys
from pathlib import Path

FOLDERS = ("MetaHumans/Nera", "MetaHumans/Common", "BellwaterLocal/NeraMotion")
REQUIRED = ("MetaHumans/Nera/BP_Nera", "BellwaterLocal/NeraMotion/Nera_ABP_Unarmed",
            "BellwaterLocal/NeraMotion/Strike1", "BellwaterLocal/NeraMotion/Strike2")


def stage(source, work):
    assets = []
    for folder in FOLDERS:
        root = source / folder
        if not root.is_dir() or root.resolve() != root.absolute():
            raise ValueError("Missing or linked private folder " + folder)
        if (work / "Content" / folder).exists():
            raise ValueError("Use a fresh package workspace")
        for asset in sorted(root.rglob("*")):
            if asset.is_symlink():
                raise ValueError("Linked content in " + folder)
            if asset.suffix.lower() in {".uasset", ".ubulk", ".uexp", ".uptnl"} and asset.is_file():
                assets.append(asset.relative_to(source))
    for name in REQUIRED:
        path = Path(name + ".uasset")
        if path not in assets or not (source / path).stat().st_size:
            raise ValueError("Missing private runtime asset " + name)
    ini = work / "Config/DefaultGame.ini"
    if "[Bellwater.Appearance]" in ini.read_text():
        raise ValueError("Unexpected appearance override")
    for path in assets:
        dest = work / "Content" / path
        dest.parent.mkdir(exist_ok=True, parents=True)
        shutil.copyfile(source / path, dest)
    with ini.open("a") as config:
        config.write("\n[/Script/UnrealEd.ProjectPackagingSettings]\n")
        for folder in FOLDERS:
            config.write(f'+DirectoriesToAlwaysCook=(Path="/Game/{folder}")\n')
        config.write("\n[Bellwater.Appearance]\nAssembledClass=/Game/MetaHumans/Nera/BP_Nera.BP_Nera_C\n")
    print(f"Staged {len(assets)} private files. Verify the assembled player in the cooked game.")


if __name__ == "__main__":
    try:
        stage(Path(sys.argv[1]).absolute(), Path(sys.argv[2]).absolute())
    except ValueError as error:
        sys.exit(str(error))

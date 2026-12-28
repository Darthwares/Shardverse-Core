"""Check package isolation without committing or loading any Epic assets."""
import runpy
import tempfile
import unittest
from pathlib import Path

tool = runpy.run_path(str(Path(__file__).resolve().parents[1] / "Tools/StageNera.py"))


class NeraCook(unittest.TestCase):
    def setUp(self):
        tmp = tempfile.TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        self.work = Path(tmp.name).resolve() / "build"
        self.source = self.work.parent / "local"
        self.ini = self.work / "Config/DefaultGame.ini"
        self.ini.parent.mkdir(parents=True)
        self.ini.write_text("[/Script/UnrealEd.ProjectPackagingSettings]\n")
        for folder in tool["FOLDERS"]:
            (self.source / folder).mkdir(parents=True)
        for name in tool["REQUIRED"]:
            (self.source / (name + ".uasset")).write_bytes(b"test")

    def test_only_runtime(self):
        for rel in ("MetaHumans/Nera/session.txt", "MetaHumans/Other/BP_Other.uasset",
                    "Performances/Nera/audio.uasset", "BellwaterLocal/Combat/Slash1.uasset"):
            path = self.source / rel
            path.parent.mkdir(exist_ok=True, parents=True)
            path.touch()
        tool["stage"](self.source, self.work)
        content = self.work / "Content"
        self.assertEqual({str(p.relative_to(content)) for p in content.rglob("*") if p.is_file()},
                         {name + ".uasset" for name in tool["REQUIRED"]})
        self.assertIn("BP_Nera.BP_Nera_C", self.ini.read_text())
        self.assertEqual(self.ini.read_text().count("DirectoriesToAlwaysCook"), 3)
        with self.assertRaises(ValueError):
            tool["stage"](self.source, self.work)

    def test_no_partial_motion(self):
        (self.source / "BellwaterLocal/NeraMotion/Strike2.uasset").unlink()
        with self.assertRaises(ValueError):
            tool["stage"](self.source, self.work)
        self.assertFalse((self.work / "Content").exists())

    def test_no_links(self):
        (self.source / "MetaHumans/Common/local.uasset").symlink_to(self.ini)
        with self.assertRaises(ValueError):
            tool["stage"](self.source, self.work)
        self.assertFalse((self.work / "Content").exists())


if __name__ == "__main__":
    unittest.main()

import subprocess
import tempfile
import unittest
from pathlib import Path


CHECKER = Path(__file__).resolve().parents[1] / "check_extension_patches.cmake"


class ExtensionPatchTest(unittest.TestCase):
    def test_patch_requirements_by_source(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            (root / "extensions").mkdir()
            for config in (
                "external_extensions",
                "in_tree_extensions",
                "out_of_tree_extensions",
                "rust_based_extensions",
                "extensions/test-utils",
            ):
                (root / f"{config}.cmake").touch()
            patches = root / "patches"
            (patches / "demo").mkdir(parents=True)
            (patches / "demo/0001.patch").touch()
            local = "duckdb_extension_load(demo SOURCE_DIR local)"
            remote = "GIT_URL repo GIT_TAG rev"
            for declarations, error in (
                ([local], None),
                ([local, f"duckdb_extension_load(demo {remote} APPLY_PATCHES)"], None),
                ([local, f"duckdb_extension_load(demo {remote} SOURCE_DIR subdir)"], "no APPLY_PATCHES"),
                (
                    [f"duckdb_extension_load(demo {remote} APPLY_PATCHES)", f"duckdb_extension_load(demo {remote})"],
                    "no APPLY_PATCHES",
                ),
                (["duckdb_extension_load(demo SOURCE_DIR local APPLY_PATCHES)"], "requires a Git fetch"),
                ([], "demo: 1 patch exists, no APPLY_PATCHES"),
                ([local, f"duckdb_extension_load(other {remote} APPLY_PATCHES)"], "other: no patches"),
            ):
                with self.subTest(declarations=declarations):
                    (root / "bundled_extensions.cmake").write_text("\n".join(declarations))
                    result = subprocess.run(
                        ["cmake", f"-DCONFIG_DIR={root}", f"-DPATCH_DIR={patches}", "-P", str(CHECKER)],
                        capture_output=True,
                        text=True,
                    )
                    if error is None:
                        self.assertEqual(result.returncode, 0, result.stderr)
                    else:
                        self.assertNotEqual(result.returncode, 0)
                        self.assertIn(error, result.stderr)

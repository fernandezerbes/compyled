import os

import lit.formats

if not hasattr(config, "cpy_path"):
    lit_config.fatal(
        "Run lit on the build directory (e.g. `lit -v build/test`) "
        "or build the `check-cpy` target."
    )

config.name = "cpy"
config.test_format = lit.formats.ShTest()
config.suffixes = [".py"]
config.excludes = ["lit.cfg.py"]

# Match `cpy` only as a whole word, so that paths containing it are left untouched.
config.substitutions.append((r"(?<![\w./%-])cpy(?![\w./-])", config.cpy_path))
config.substitutions.append(("%python", config.python_executable))

# FileCheck and not
config.environment["PATH"] = os.pathsep.join(
    [config.llvm_tools_dir, config.environment.get("PATH", "")]
)

"""AST builder entries for the preflight gate (see lambda-core/builder/lambda_ast.py)."""
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parents[2] / "lambda-core" / "builder"))
import lambda_ast  # noqa: E402

SOURCES = lambda_ast.make_sources(__file__)
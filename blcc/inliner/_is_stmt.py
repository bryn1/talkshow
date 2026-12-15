from __future__ import annotations

from blcc import ast

def _is_stmt(s):
    return isinstance(s, (ast.Compound, ast.ExprStmt, ast.If, ast.While,
                          ast.DoWhile, ast.For, ast.Switch, ast.Case,
                          ast.CaseRange, ast.Default, ast.Break,
                          ast.Continue, ast.Return, ast.Goto,
                          ast.ComputedGoto, ast.Label,
                          ast.LabelDecl, ast.AsmStmt, ast.VarDecl,
                          ast.StmtExpr))

-- Copyright (c) 2026 Deniz Eren <deniz.eren@outlook.com>
-- SPDX-License-Identifier: MIT

-- need:: COMP_DOCS_0005

import Specs

/-- Emit `build/formal/needs.json` for Sphinx-Needs external ingestion. -/
def main (args : List String) : IO UInt32 := do
  match args with
  | [outPath] =>
    let payload := Specs.renderNeedsJson Specs.allFormalNeeds
    IO.FS.writeFile outPath payload
    return 0
  | _ =>
    IO.eprintln "usage: ExportNeeds.lean <output-json-path>"
    return 2

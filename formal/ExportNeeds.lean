-- Copyright (c) 2026 Deniz Eren <deniz.eren@outlook.com>
-- SPDX-License-Identifier: MIT

-- need:: COMP_DOCS_0005

import Common.Trace
import Canonical
import Design

/-- Emit `build/formal/needs.json` for Sphinx-Needs external ingestion. -/
def main (args : List String) : IO UInt32 := do
  match args with
  | [outPath] =>
    let allNeeds := Canonical.allNeeds ++ Design.allNeeds
    let payload := Common.renderNeedsJson allNeeds
    IO.FS.writeFile outPath payload
    return 0
  | _ =>
    IO.eprintln "usage: ExportNeeds.lean <output-json-path>"
    return 2

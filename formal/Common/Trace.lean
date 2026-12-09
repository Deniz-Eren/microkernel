-- Copyright (c) 2026 Deniz Eren <deniz.eren@outlook.com>
-- SPDX-License-Identifier: MIT

/-!
Traceability record schema exported from `formal/Canonical/` and
`formal/Design/` into `build/formal/needs.json` for Sphinx-Needs
`needs_external_needs` (WDR_0017).
-/

namespace Common

/-- One fine-grained requirement declared in Lean 4 and exported to Sphinx. -/
structure FormalNeed where
  id : String
  needType : String
  title : String
  content : String
  status : String
  derives : List String
  traces : List String
  tags : List String
  posix : String
  sourceFile : String
  deriving Repr, DecidableEq

/-- Escape a string for JSON emission. -/
def jsonEscape (s : String) : String :=
  String.ofList <| s.toList.flatMap fun c =>
    match c with
    | '"'  => ['\\', '"']
    | '\\' => ['\\', '\\']
    | '\n' => ['\\', 'n']
    | '\r' => ['\\', 'r']
    | '\t' => ['\\', 't']
    | ch   => [ch]

/-- Render a JSON string literal. -/
def jsonStr (s : String) : String :=
  "\"" ++ jsonEscape s ++ "\""

/-- Render a JSON array of strings. -/
def jsonStrList (xs : List String) : String :=
  "[" ++ String.intercalate ", " (xs.map jsonStr) ++ "]"

/-- Render one `FormalNeed` as a Sphinx-Needs JSON object entry. -/
def FormalNeed.toJsonEntry (n : FormalNeed) : String :=
  let fields := [
    "\"id\": " ++ jsonStr n.id,
    "\"type\": " ++ jsonStr n.needType,
    "\"title\": " ++ jsonStr n.title,
    "\"content\": " ++ jsonStr n.content,
    "\"status\": " ++ jsonStr n.status,
    "\"derives\": " ++ jsonStrList n.derives,
    "\"traces\": " ++ jsonStrList n.traces,
    "\"tags\": " ++ jsonStrList n.tags,
    "\"posix\": " ++ jsonStr n.posix,
    "\"docname\": " ++ jsonStr n.sourceFile
  ]
  jsonStr n.id ++ ": {" ++ String.intercalate ", " fields ++ "}"

/-- Render a full Sphinx-Needs 9 compatible `needs.json` document. -/
def renderNeedsJson (items : List FormalNeed) : String :=
  let entries := items.map FormalNeed.toJsonEntry
  let body := String.intercalate ",\n        " entries
  let needsBlock :=
    if items.isEmpty then "{}" else "{\n        " ++ body ++ "\n      }"
  "{\n" ++
  "  \"created\": \"2026-01-01T00:00:00Z\",\n" ++
  "  \"current_version\": \"1.0\",\n" ++
  "  \"project\": \"microkernel\",\n" ++
  "  \"versions\": {\n" ++
  "    \"1.0\": {\n" ++
  "      \"created\": \"2026-01-01T00:00:00Z\",\n" ++
  "      \"needs_amount\": " ++ toString items.length ++ ",\n" ++
  "      \"needs\": " ++ needsBlock ++ "\n" ++
  "    }\n" ++
  "  }\n" ++
  "}\n"

end Common

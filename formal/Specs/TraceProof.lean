-- Copyright (c) 2026 Deniz Eren <deniz.eren@outlook.com>
-- SPDX-License-Identifier: MIT

-- need:: VER_DOCS_0010

import Specs.Trace

namespace Specs.TraceProof

private def sampleNeed : Specs.FormalNeed :=
  { id := "SWR_BOOT_9999"
    needType := "swr"
    title := "A \"q\""
    content := "L1\nL2"
    status := "active"
    derives := ["SWR_BOOT_0007"]
    traces := ["WDR_0017"]
    tags := []
    posix := ""
    sourceFile := "T.lean" }

/-- JSON escaping escapes double quotes, backslashes, and newlines. -/
theorem jsonEscape_special_chars :
    Specs.jsonEscape "a\"b\\c\nd" = "a\\\"b\\\\c\\nd" := by
  decide

/-- JSON string-list helper formats multiple identifiers cleanly. -/
theorem jsonStrList_two :
    Specs.jsonStrList ["A", "B"] = "[\"A\", \"B\"]" := by
  decide

/-- Empty needs list exports `needs_amount: 0` and an empty `needs` object. -/
theorem renderNeedsJson_empty_exact :
    Specs.renderNeedsJson [] =
      "{\n" ++
      "  \"created\": \"2026-01-01T00:00:00Z\",\n" ++
      "  \"current_version\": \"1.0\",\n" ++
      "  \"project\": \"microkernel\",\n" ++
      "  \"versions\": {\n" ++
      "    \"1.0\": {\n" ++
      "      \"created\": \"2026-01-01T00:00:00Z\",\n" ++
      "      \"needs_amount\": 0,\n" ++
      "      \"needs\": {}\n" ++
      "    }\n" ++
      "  }\n" ++
      "}\n" := by
  decide

/-- `FormalNeed.toJsonEntry` renders all Sphinx-Needs fields and escapes. -/
theorem sampleNeed_toJsonEntry_exact :
    sampleNeed.toJsonEntry =
      "\"SWR_BOOT_9999\": {\"id\": \"SWR_BOOT_9999\", \"type\": \"swr\", " ++
      "\"title\": \"A \\\"q\\\"\", \"content\": \"L1\\nL2\", " ++
      "\"status\": \"active\", \"derives\": [\"SWR_BOOT_0007\"], " ++
      "\"traces\": [\"WDR_0017\"], \"tags\": [], \"posix\": \"\", " ++
      "\"docname\": \"T.lean\"}" := by
  have h1 : Specs.jsonStr "SWR_BOOT_9999" = "\"SWR_BOOT_9999\"" := by decide
  have h2 : Specs.jsonStr "swr" = "\"swr\"" := by decide
  have h3 : Specs.jsonStr "A \"q\"" = "\"A \\\"q\\\"\"" := by decide
  have h4 : Specs.jsonStr "L1\nL2" = "\"L1\\nL2\"" := by decide
  have h5 : Specs.jsonStr "active" = "\"active\"" := by decide
  have h6 : Specs.jsonStrList ["SWR_BOOT_0007"] = "[\"SWR_BOOT_0007\"]" := by
    decide
  have h7 : Specs.jsonStrList ["WDR_0017"] = "[\"WDR_0017\"]" := by decide
  have h8 : Specs.jsonStrList [] = "[]" := by decide
  have h9 : Specs.jsonStr "" = "\"\"" := by decide
  have h10 : Specs.jsonStr "T.lean" = "\"T.lean\"" := by decide
  simp [Specs.FormalNeed.toJsonEntry, sampleNeed, h1, h2, h3, h4, h5, h6, h7,
    h8, h9, h10]

/-- Singleton `renderNeedsJson` sets `needs_amount` to 1 and embeds entry. -/
theorem renderNeedsJson_singleton_exact :
    Specs.renderNeedsJson [sampleNeed] =
      "{\n" ++
      "  \"created\": \"2026-01-01T00:00:00Z\",\n" ++
      "  \"current_version\": \"1.0\",\n" ++
      "  \"project\": \"microkernel\",\n" ++
      "  \"versions\": {\n" ++
      "    \"1.0\": {\n" ++
      "      \"created\": \"2026-01-01T00:00:00Z\",\n" ++
      "      \"needs_amount\": 1,\n" ++
      "      \"needs\": {\n" ++
      "        " ++ sampleNeed.toJsonEntry ++ "\n" ++
      "      }\n" ++
      "    }\n" ++
      "  }\n" ++
      "}\n" := by
  have h1 : toString (1 : Nat) = "1" := by decide
  have h2 : String.intercalate ",\n        " [sampleNeed.toJsonEntry] =
      sampleNeed.toJsonEntry := rfl
  simp [Specs.renderNeedsJson, h1, h2, ← String.append_assoc]
  simp [String.append_assoc]

end Specs.TraceProof

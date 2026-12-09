-- Copyright (c) 2026 Deniz Eren <deniz.eren@outlook.com>
-- SPDX-License-Identifier: MIT

-- need:: VER_DOCS_0010

import Common.Trace

namespace Common.TraceProof

private def sampleNeed : Common.FormalNeed :=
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
    Common.jsonEscape "a\"b\\c\nd" = "a\\\"b\\\\c\\nd" := by
  decide

/-- JSON string-list helper formats multiple identifiers cleanly. -/
theorem jsonStrList_two :
    Common.jsonStrList ["A", "B"] = "[\"A\", \"B\"]" := by
  decide

/-- Empty need list renders an exact Sphinx-Needs 9 schema envelope. -/
theorem renderNeedsJson_empty :
    Common.renderNeedsJson [] =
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
  rfl

/-- One escaped need record renders exact Sphinx-Needs 9 JSON fields. -/
theorem toJsonEntry_sample :
    sampleNeed.toJsonEntry =
      "\"SWR_BOOT_9999\": {" ++
      "\"id\": \"SWR_BOOT_9999\", \"type\": \"swr\", " ++
      "\"title\": \"A \\\"q\\\"\", \"content\": \"L1\\nL2\", " ++
      "\"status\": \"active\", \"derives\": [\"SWR_BOOT_0007\"], " ++
      "\"traces\": [\"WDR_0017\"], \"tags\": [], \"posix\": \"\", " ++
      "\"docname\": \"T.lean\"}" := by
  have h1 : Common.jsonStr "SWR_BOOT_9999" = "\"SWR_BOOT_9999\"" := by decide
  have h2 : Common.jsonStr "swr" = "\"swr\"" := by decide
  have h3 : Common.jsonStr "A \"q\"" = "\"A \\\"q\\\"\"" := by decide
  have h4 : Common.jsonStr "L1\nL2" = "\"L1\\nL2\"" := by decide
  have h5 : Common.jsonStr "active" = "\"active\"" := by decide
  have h6 : Common.jsonStrList ["SWR_BOOT_0007"] = "[\"SWR_BOOT_0007\"]" := by
    decide
  have h7 : Common.jsonStrList ["WDR_0017"] = "[\"WDR_0017\"]" := by decide
  have h8 : Common.jsonStrList [] = "[]" := by decide
  have h9 : Common.jsonStr "" = "\"\"" := by decide
  have h10 : Common.jsonStr "T.lean" = "\"T.lean\"" := by decide
  simp [Common.FormalNeed.toJsonEntry, sampleNeed, h1, h2, h3, h4, h5, h6, h7,
    h8, h9, h10]

/-- Singleton `renderNeedsJson` sets `needs_amount` to 1 and embeds entry. -/
theorem renderNeedsJson_singleton_exact :
    Common.renderNeedsJson [sampleNeed] =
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
  simp [Common.renderNeedsJson, h1, h2, ← String.append_assoc]
  simp [String.append_assoc]

end Common.TraceProof

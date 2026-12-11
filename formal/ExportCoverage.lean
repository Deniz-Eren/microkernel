-- Copyright (c) 2026 Deniz Eren <deniz.eren@outlook.com>
-- SPDX-License-Identifier: MIT

-- need:: COMP_DOCS_0005

import Lean
import Common.Trace
import Canonical
import Extracted
import Design

/-!
Compiler-verified Lean 4 environment inspector. Loads the compiled `Canonical`,
`Extracted`, and `Design` `.olean` libraries and exports JSON coverage data for
canonical/design predicates, model functions, lifted LLVM IR functions, and
proof/IR-proof theorems into `build/formal/coverage-lean.json`.
-/

namespace ExportCoverage

open Lean

private def moduleOf (env : Environment) (n : Name) : String :=
  match env.getModuleIdxFor? n with
  | some idx =>
    match env.header.moduleNames[idx.toNat]? with
    | some m => m.toString
    | none => ""
  | none => ""

private def lastComponent (n : Name) : String :=
  match n with
  | .str _ s => s
  | _ => ""

private def isAuxSuffix (s : String) : Bool :=
  s.startsWith "_" || s.startsWith "match_" || s.startsWith "eq_" ||
  s == "mk" || s == "rec" || s == "recOn" || s == "casesOn" ||
  s == "noConfusion" || s == "noConfusionType" || s == "ctorIdx" ||
  s == "below" || s == "brecOn" || s == "binductionOn" ||
  s == "sizeOf_spec" || s == "allNeeds" || s.endsWith "Needs"

private def isDerivedInstSegment (s : String) : Bool :=
  match s.toList with
  | 'i' :: 'n' :: 's' :: 't' :: c :: _ => Char.isUpper c
  | _ => false

private def hasInstComponent : Name → Bool
  | .str p s => isDerivedInstSegment s || hasInstComponent p
  | .num p _ => hasInstComponent p
  | .anonymous => false

private def isUserDecl (env : Environment) (n : Name) : Bool :=
  !n.isInternal && !isPrivateName n && !env.isProjectionFn n &&
  !hasInstComponent n && !isAuxSuffix (lastComponent n)

private def returnsProp : Expr → Bool
  | .forallE _ _ body _ => returnsProp body
  | .sort lvl => lvl.isZero
  | _ => false

private def returnsSort : Expr → Bool
  | .forallE _ _ body _ => returnsSort body
  | .sort _ => true
  | _ => false

private def conclusionOf : Expr → Expr
  | .forallE _ _ body _ => conclusionOf body
  | e => e

private def collectHypConsts : Expr → NameSet → NameSet
  | .forallE _ dom body _, acc =>
    let acc' := dom.getUsedConstants.foldl (init := acc) fun s c => s.insert c
    collectHypConsts body acc'
  | _, acc => acc

private def collectSpecRefs (env : Environment) :
    Nat → List Name → NameSet → NameSet
  | 0, _, visited => visited
  | _, [], visited => visited
  | fuel + 1, n :: rest, visited =>
    if visited.contains n then
      collectSpecRefs env fuel rest visited
    else
      let visited' := visited.insert n
      let modStr := moduleOf env n
      let next :=
        if modStr.startsWith "Canonical." ||
           (modStr.startsWith "Design." && modStr.endsWith "Spec") then
          match env.find? n with
          | some (.defnInfo d) => d.value.getUsedConstants.toList
          | _ => []
        else
          []
      collectSpecRefs env fuel (next ++ rest) visited'

private def insertSorted (xs : List String) : List String :=
  (xs.eraseDups).mergeSort (· < ·)

private def renderCoverageJson
    (canonPreds designSpecPreds provedCanon assumedCanon provedDesignSpec
     modelFns proofModelFns extractedFns irExtractedFns irModelFns
     proofThms irProofThms : List String) : String :=
  let fields := [
    "  \"canonical_predicates\": " ++ Common.jsonStrList canonPreds,
    "  \"design_spec_predicates\": " ++ Common.jsonStrList designSpecPreds,
    "  \"proved_canonical_predicates\": " ++ Common.jsonStrList provedCanon,
    "  \"assumed_canonical_predicates\": " ++ Common.jsonStrList assumedCanon,
    "  \"proved_design_spec_predicates\": " ++
      Common.jsonStrList provedDesignSpec,
    "  \"design_model_functions\": " ++ Common.jsonStrList modelFns,
    "  \"proof_referenced_model_functions\": " ++
      Common.jsonStrList proofModelFns,
    "  \"extracted_functions\": " ++ Common.jsonStrList extractedFns,
    "  \"ir_proved_extracted_functions\": " ++
      Common.jsonStrList irExtractedFns,
    "  \"ir_proved_model_functions\": " ++ Common.jsonStrList irModelFns,
    "  \"proof_theorems\": " ++ Common.jsonStrList proofThms,
    "  \"ir_proof_theorems\": " ++ Common.jsonStrList irProofThms
  ]
  "{\n" ++ String.intercalate ",\n" fields ++ "\n}\n"

def inspectEnv (env : Environment) : String :=
  Id.run do
    let mut canonPreds : List Name := []
    let mut designSpecPreds : List Name := []
    let mut modelFns : List Name := []
    let mut extractedFns : List Name := []
    let mut proofThms : List String := []
    let mut irProofThms : List String := []
    let mut proofRefs : NameSet := {}
    let mut hypRefs : NameSet := {}
    let mut irProofRefs : NameSet := {}

    for (name, info) in env.constants.fold (init := #[])
        (fun acc n i => acc.push (n, i)) do
      if !isUserDecl env name then
        continue
      let modStr := moduleOf env name
      match info with
      | .defnInfo d =>
        if modStr.startsWith "Canonical." && returnsProp d.type then
          canonPreds := name :: canonPreds
        else if modStr.startsWith "Design." && modStr.endsWith "Spec" &&
                returnsProp d.type then
          designSpecPreds := name :: designSpecPreds
        else if modStr.startsWith "Design." && modStr.endsWith "Model" &&
                !returnsSort d.type then
          modelFns := name :: modelFns
        else if modStr.startsWith "Extracted." && !returnsSort d.type then
          extractedFns := name :: extractedFns
      | .thmInfo t =>
        let conclConsts := (conclusionOf t.type).getUsedConstants
        let hypConsts := (collectHypConsts t.type {}).toList
        if modStr.startsWith "Design." && modStr.endsWith "IRProof" then
          irProofThms := name.toString :: irProofThms
          for c in conclConsts do
            irProofRefs := irProofRefs.insert c
          proofRefs := collectSpecRefs env 4096 conclConsts.toList proofRefs
          hypRefs := collectSpecRefs env 4096 hypConsts hypRefs
        else if modStr.startsWith "Design." && modStr.endsWith "Proof" then
          proofThms := name.toString :: proofThms
          proofRefs := collectSpecRefs env 4096 conclConsts.toList proofRefs
          hypRefs := collectSpecRefs env 4096 hypConsts hypRefs
      | _ => pure ()

    let toNames (xs : List Name) := insertSorted (xs.map Name.toString)
    let provedCanon := toNames (canonPreds.filter proofRefs.contains)
    let assumedCanon :=
      toNames (canonPreds.filter fun n =>
        hypRefs.contains n && !proofRefs.contains n)
    let provedSpec := toNames (designSpecPreds.filter proofRefs.contains)
    let proofModel := toNames (modelFns.filter proofRefs.contains)
    let irExt := toNames (extractedFns.filter irProofRefs.contains)
    let irModel := toNames (modelFns.filter irProofRefs.contains)

    return renderCoverageJson
      (toNames canonPreds) (toNames designSpecPreds)
      provedCanon assumedCanon provedSpec
      (toNames modelFns) proofModel (toNames extractedFns) irExt irModel
      (insertSorted proofThms) (insertSorted irProofThms)

end ExportCoverage

/-- Emit `build/formal/coverage-lean.json` for formal coverage reporting. -/
def main (args : List String) : IO UInt32 := do
  match args with
  | [outPath] =>
    Lean.initSearchPath (← Lean.findSysroot)
    let env ← Lean.importModules
      #[{ module := `Canonical },
        { module := `Extracted },
        { module := `Design }] {}
    let payload := ExportCoverage.inspectEnv env
    IO.FS.writeFile outPath payload
    return 0
  | _ =>
    IO.eprintln "usage: ExportCoverage.lean <output-json-path>"
    return 2

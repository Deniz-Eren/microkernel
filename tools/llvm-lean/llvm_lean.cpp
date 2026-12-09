/**
 * @file     llvm_lean.cpp
 * @brief    Fail-closed LLVM 14 IR-to-Lean 4 extractor for freestanding C17
 *
 * @copyright
 * Copyright (c) 2026 Deniz Eren <deniz.eren@outlook.com>
 * SPDX-License-Identifier: MIT
 *
 */

/* need:: COMP_DOCS_0006 */

#include <cstdint>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>
#include <unordered_map>
#include <vector>

#include <llvm/IR/BasicBlock.h>
#include <llvm/IR/Constants.h>
#include <llvm/IR/Function.h>
#include <llvm/IR/InlineAsm.h>
#include <llvm/IR/Instructions.h>
#include <llvm/IR/LLVMContext.h>
#include <llvm/IR/Module.h>
#include <llvm/IR/Operator.h>
#include <llvm/IRReader/IRReader.h>
#include <llvm/Support/SourceMgr.h>

namespace {

bool isSupportedIntWidth(unsigned bits) {
    return bits == 1 || bits == 8 || bits == 16 || bits == 32 || bits == 64;
}

bool isSupportedBvWidth(unsigned bits) {
    return bits == 8 || bits == 16 || bits == 32 || bits == 64;
}

std::string leanTypeFor(const llvm::Type *ty, std::string &err) {
    if (const auto *ity = llvm::dyn_cast<llvm::IntegerType>(ty)) {
        unsigned bits = ity->getBitWidth();
        if (!isSupportedIntWidth(bits)) {
            err = "unsupported integer width i" + std::to_string(bits);
            return "";
        }
        return (bits == 1) ? "Bool" : ("BitVec " + std::to_string(bits));
    }
    err = "unsupported LLVM type (only integer i1/i8/i16/i32/i64 supported)";
    return "";
}

std::string hexLit(uint64_t val, unsigned bits) {
    std::ostringstream oss;
    oss << "0x" << std::hex << std::uppercase << val << "#" << std::dec << bits;
    return oss.str();
}

bool formatValue(const llvm::Value *v,
                 const std::unordered_map<const llvm::Value *, std::string> &m,
                 std::string &out, std::string &err) {
    if (const auto *ci = llvm::dyn_cast<llvm::ConstantInt>(v)) {
        unsigned bits = ci->getBitWidth();
        if (!isSupportedIntWidth(bits)) {
            err = "unsupported constant width i" + std::to_string(bits);
            return false;
        }
        if (bits == 1) {
            out = ci->isZero() ? "false" : "true";
            return true;
        }
        out = hexLit(ci->getZExtValue(), bits);
        return true;
    }
    auto it = m.find(v);
    if (it != m.end()) {
        out = it->second;
        return true;
    }
    err = "unsupported or unresolved LLVM operand";
    return false;
}

bool resolveMmioAddr(
    const llvm::Value *ptr,
    const std::unordered_map<const llvm::Value *, std::string> &m,
    std::string &out, std::string &err) {
    const auto *pty = llvm::dyn_cast<llvm::PointerType>(ptr->getType());
    if (!pty || pty->getAddressSpace() != 0) {
        err = "MMIO pointer must be in address space 0";
        return false;
    }
    if (const auto *ce = llvm::dyn_cast<llvm::ConstantExpr>(ptr)) {
        if (ce->getOpcode() == llvm::Instruction::IntToPtr) {
            const llvm::Value *op = ce->getOperand(0);
            if (const auto *ci = llvm::dyn_cast<llvm::ConstantInt>(op)) {
                if (ci->getBitWidth() == 64) {
                    out = hexLit(ci->getZExtValue(), 64);
                    return true;
                }
            }
        }
    }
    if (const auto *i2p = llvm::dyn_cast<llvm::IntToPtrInst>(ptr)) {
        const llvm::Value *op = i2p->getOperand(0);
        if (const auto *ity =
                llvm::dyn_cast<llvm::IntegerType>(op->getType())) {
            if (ity->getBitWidth() == 64) {
                return formatValue(op, m, out, err);
            }
        }
    }
    err = "MMIO pointer must be a 64-bit inttoptr expression";
    return false;
}

bool isCanonicalWfiHaltBlock(const llvm::BasicBlock *bb) {
    const auto &insts = *bb;
    if (insts.size() != 2) {
        return false;
    }
    auto it = insts.begin();
    const auto *call = llvm::dyn_cast<llvm::CallInst>(&*it);
    if (!call || !call->getType()->isVoidTy() || call->hasOperandBundles() ||
        call->arg_size() != 0) {
        return false;
    }
    const auto *ia = llvm::dyn_cast<llvm::InlineAsm>(call->getCalledOperand());
    if (!ia || !ia->hasSideEffects() || ia->getAsmString() != "wfi" ||
        !ia->getConstraintString().empty()) {
        return false;
    }
    ++it;
    const auto *br = llvm::dyn_cast<llvm::BranchInst>(&*it);
    return br != nullptr && br->isUnconditional() && br->getSuccessor(0) == bb;
}

bool liftFunction(const llvm::Function &fn, std::ostream &os,
                  std::string &err) {
    if (!fn.getReturnType()->isVoidTy()) {
        err = "function '" + fn.getName().str() +
              "': only void trace-returning functions are supported";
        return false;
    }
    if (fn.isVarArg()) {
        err = "function '" + fn.getName().str() + "': varargs are unsupported";
        return false;
    }
    if (fn.empty()) {
        err = "function '" + fn.getName().str() + "' has no body";
        return false;
    }

    const llvm::BasicBlock &entry = fn.getEntryBlock();
    const llvm::BasicBlock *allowedHalt = nullptr;
    if (fn.size() == 2) {
        const auto *br =
            llvm::dyn_cast<llvm::BranchInst>(entry.getTerminator());
        if (!br || !br->isUnconditional()) {
            err = "function '" + fn.getName().str() +
                  "': unsupported multi-block CFG";
            return false;
        }
        const llvm::BasicBlock *succ = br->getSuccessor(0);
        if (succ == &entry || !isCanonicalWfiHaltBlock(succ)) {
            err = "function '" + fn.getName().str() +
                  "': second block must be a canonical wfi halt loop";
            return false;
        }
        allowedHalt = succ;
    } else if (fn.size() != 1) {
        err = "function '" + fn.getName().str() + "': unsupported CFG with " +
              std::to_string(fn.size()) + " basic blocks";
        return false;
    }

    std::unordered_map<const llvm::Value *, std::string> names;
    std::vector<std::pair<std::string, std::string>> params;
    unsigned argIdx = 0;
    for (const llvm::Argument &arg : fn.args()) {
        std::string lty = leanTypeFor(arg.getType(), err);
        if (lty.empty()) {
            err = "function '" + fn.getName().str() + "' arg: " + err;
            return false;
        }
        std::string aname = "a" + std::to_string(argIdx++);
        names[&arg] = aname;
        params.push_back({aname, lty});
    }

    std::vector<std::string> lets;
    std::vector<std::string> events;
    unsigned valIdx = 0;
    unsigned readIdx = 0;

    for (const llvm::Instruction &inst : entry) {
        if (const auto *ret = llvm::dyn_cast<llvm::ReturnInst>(&inst)) {
            if (ret->getReturnValue() != nullptr) {
                err = "non-void return instruction unsupported";
                return false;
            }
            continue;
        }
        if (const auto *br = llvm::dyn_cast<llvm::BranchInst>(&inst)) {
            if (allowedHalt != nullptr && br->isUnconditional() &&
                br->getSuccessor(0) == allowedHalt) {
                continue;
            }
            err = "unsupported branch instruction in '" + fn.getName().str() +
                  "'";
            return false;
        }
        if (const auto *i2p = llvm::dyn_cast<llvm::IntToPtrInst>(&inst)) {
            const auto *srcTy = llvm::dyn_cast<llvm::IntegerType>(
                i2p->getOperand(0)->getType());
            const auto *dstTy =
                llvm::dyn_cast<llvm::PointerType>(i2p->getType());
            if (!srcTy || srcTy->getBitWidth() != 64 || !dstTy ||
                dstTy->getAddressSpace() != 0) {
                err = "unsupported inttoptr (only i64 to addrspace(0) ptr)";
                return false;
            }
            continue;
        }
        if (const auto *bin = llvm::dyn_cast<llvm::BinaryOperator>(&inst)) {
            const auto *ity = llvm::dyn_cast<llvm::IntegerType>(bin->getType());
            if (!ity || !isSupportedBvWidth(ity->getBitWidth())) {
                err = "binary operator requires bitvector i8/i16/i32/i64";
                return false;
            }
            if (const auto *obo =
                    llvm::dyn_cast<llvm::OverflowingBinaryOperator>(bin)) {
                if (obo->hasNoSignedWrap() || obo->hasNoUnsignedWrap()) {
                    err =
                        "poison flags (nsw/nuw) are unsupported (fail-closed)";
                    return false;
                }
            }
            if (const auto *peo =
                    llvm::dyn_cast<llvm::PossiblyExactOperator>(bin)) {
                if (peo->isExact()) {
                    err = "poison flag (exact) is unsupported (fail-closed)";
                    return false;
                }
            }
            std::string lty = leanTypeFor(bin->getType(), err);
            if (lty.empty()) {
                return false;
            }
            std::string lhs, rhs;
            if (!formatValue(bin->getOperand(0), names, lhs, err) ||
                !formatValue(bin->getOperand(1), names, rhs, err)) {
                return false;
            }
            unsigned bits = ity->getBitWidth();
            auto checkShiftConst = [&]() -> bool {
                const auto *ci =
                    llvm::dyn_cast<llvm::ConstantInt>(bin->getOperand(1));
                if (!ci || ci->getZExtValue() >= bits) {
                    err = "shift amount must be constant < bitwidth";
                    return false;
                }
                return true;
            };
            std::string expr;
            switch (bin->getOpcode()) {
            case llvm::Instruction::Add:
                expr = lhs + " + " + rhs;
                break;
            case llvm::Instruction::Sub:
                expr = lhs + " - " + rhs;
                break;
            case llvm::Instruction::Mul:
                expr = lhs + " * " + rhs;
                break;
            case llvm::Instruction::And:
                expr = lhs + " &&& " + rhs;
                break;
            case llvm::Instruction::Or:
                expr = lhs + " ||| " + rhs;
                break;
            case llvm::Instruction::Xor:
                expr = lhs + " ^^^ " + rhs;
                break;
            case llvm::Instruction::Shl:
                if (!checkShiftConst()) {
                    return false;
                }
                expr = lhs + " <<< " + rhs;
                break;
            case llvm::Instruction::LShr:
                if (!checkShiftConst()) {
                    return false;
                }
                expr = lhs + " >>> " + rhs;
                break;
            case llvm::Instruction::AShr:
                if (!checkShiftConst()) {
                    return false;
                }
                expr = "BitVec.sshiftRight' " + lhs + " " + rhs;
                break;
            default:
                err = std::string("unsupported binary opcode: ") +
                      bin->getOpcodeName();
                return false;
            }
            std::string vname = "v" + std::to_string(valIdx++);
            names[&inst] = vname;
            lets.push_back("  let " + vname + " : " + lty + " := " + expr);
            continue;
        }
        if (const auto *cast = llvm::dyn_cast<llvm::CastInst>(&inst)) {
            const auto *srcTy = llvm::dyn_cast<llvm::IntegerType>(
                cast->getOperand(0)->getType());
            const auto *dstTy =
                llvm::dyn_cast<llvm::IntegerType>(cast->getType());
            if (!srcTy || !isSupportedBvWidth(srcTy->getBitWidth()) || !dstTy ||
                !isSupportedBvWidth(dstTy->getBitWidth())) {
                err = "cast requires bitvector i8/i16/i32/i64 src and dst";
                return false;
            }
            std::string lty = leanTypeFor(cast->getType(), err);
            if (lty.empty()) {
                return false;
            }
            std::string op;
            if (!formatValue(cast->getOperand(0), names, op, err)) {
                return false;
            }
            unsigned dstBits = dstTy->getBitWidth();
            std::string expr;
            if (llvm::isa<llvm::ZExtInst>(cast)) {
                expr =
                    "BitVec.zeroExtend " + std::to_string(dstBits) + " " + op;
            } else if (llvm::isa<llvm::TruncInst>(cast)) {
                expr = "BitVec.truncate " + std::to_string(dstBits) + " " + op;
            } else if (llvm::isa<llvm::SExtInst>(cast)) {
                expr =
                    "BitVec.signExtend " + std::to_string(dstBits) + " " + op;
            } else {
                err = std::string("unsupported cast opcode: ") +
                      cast->getOpcodeName();
                return false;
            }
            std::string vname = "v" + std::to_string(valIdx++);
            names[&inst] = vname;
            lets.push_back("  let " + vname + " : " + lty + " := " + expr);
            continue;
        }
        if (const auto *cmp = llvm::dyn_cast<llvm::ICmpInst>(&inst)) {
            const auto *opTy = llvm::dyn_cast<llvm::IntegerType>(
                cmp->getOperand(0)->getType());
            if (!opTy || !isSupportedBvWidth(opTy->getBitWidth())) {
                err = "icmp requires bitvector i8/i16/i32/i64 operands";
                return false;
            }
            std::string lhs, rhs;
            if (!formatValue(cmp->getOperand(0), names, lhs, err) ||
                !formatValue(cmp->getOperand(1), names, rhs, err)) {
                return false;
            }
            std::string expr;
            switch (cmp->getPredicate()) {
            case llvm::ICmpInst::ICMP_EQ:
                expr = "(" + lhs + " == " + rhs + ")";
                break;
            case llvm::ICmpInst::ICMP_NE:
                expr = "(" + lhs + " != " + rhs + ")";
                break;
            case llvm::ICmpInst::ICMP_ULT:
                expr = "decide (" + lhs + " < " + rhs + ")";
                break;
            case llvm::ICmpInst::ICMP_ULE:
                expr = "decide (" + lhs + " ≤ " + rhs + ")";
                break;
            case llvm::ICmpInst::ICMP_UGT:
                expr = "decide (" + rhs + " < " + lhs + ")";
                break;
            case llvm::ICmpInst::ICMP_UGE:
                expr = "decide (" + rhs + " ≤ " + lhs + ")";
                break;
            case llvm::ICmpInst::ICMP_SLT:
                expr = "BitVec.slt " + lhs + " " + rhs;
                break;
            case llvm::ICmpInst::ICMP_SLE:
                expr = "BitVec.sle " + lhs + " " + rhs;
                break;
            case llvm::ICmpInst::ICMP_SGT:
                expr = "BitVec.slt " + rhs + " " + lhs;
                break;
            case llvm::ICmpInst::ICMP_SGE:
                expr = "BitVec.sle " + rhs + " " + lhs;
                break;
            default:
                err = "unsupported icmp predicate";
                return false;
            }
            std::string vname = "v" + std::to_string(valIdx++);
            names[&inst] = vname;
            lets.push_back("  let " + vname + " : Bool := " + expr);
            continue;
        }
        if (const auto *sel = llvm::dyn_cast<llvm::SelectInst>(&inst)) {
            if (!sel->getCondition()->getType()->isIntegerTy(1)) {
                err = "select condition must be scalar i1";
                return false;
            }
            std::string lty = leanTypeFor(sel->getType(), err);
            if (lty.empty()) {
                return false;
            }
            std::string cond, tv, fv;
            if (!formatValue(sel->getCondition(), names, cond, err) ||
                !formatValue(sel->getTrueValue(), names, tv, err) ||
                !formatValue(sel->getFalseValue(), names, fv, err)) {
                return false;
            }
            std::string vname = "v" + std::to_string(valIdx++);
            names[&inst] = vname;
            lets.push_back("  let " + vname + " : " + lty + " := if " + cond +
                           " then " + tv + " else " + fv);
            continue;
        }
        if (const auto *ld = llvm::dyn_cast<llvm::LoadInst>(&inst)) {
            if (!ld->isVolatile()) {
                err = "non-volatile load is unsupported (fail-closed)";
                return false;
            }
            if (ld->isAtomic()) {
                err = "atomic load is unsupported (fail-closed)";
                return false;
            }
            if (ld->getAlign().value() < 4) {
                err = "volatile i32 load requires align >= 4";
                return false;
            }
            if (ld->getPointerAddressSpace() != 0) {
                err = "volatile load requires address space 0";
                return false;
            }
            const auto *ity = llvm::dyn_cast<llvm::IntegerType>(ld->getType());
            if (!ity || ity->getBitWidth() != 32) {
                err = "volatile load width must be i32";
                return false;
            }
            std::string addr;
            if (!resolveMmioAddr(ld->getPointerOperand(), names, addr, err)) {
                return false;
            }
            std::string rname = "r" + std::to_string(readIdx++);
            params.push_back({rname, "BitVec 32"});
            names[&inst] = rname;
            events.push_back("Common.MemEvent.mmioRead " + addr + " " + rname);
            continue;
        }
        if (const auto *st = llvm::dyn_cast<llvm::StoreInst>(&inst)) {
            if (!st->isVolatile()) {
                err = "non-volatile store is unsupported (fail-closed)";
                return false;
            }
            if (st->isAtomic()) {
                err = "atomic store is unsupported (fail-closed)";
                return false;
            }
            if (st->getAlign().value() < 4) {
                err = "volatile i32 store requires align >= 4";
                return false;
            }
            if (st->getPointerAddressSpace() != 0) {
                err = "volatile store requires address space 0";
                return false;
            }
            const llvm::Value *valOp = st->getValueOperand();
            const auto *ity =
                llvm::dyn_cast<llvm::IntegerType>(valOp->getType());
            if (!ity || ity->getBitWidth() != 32) {
                err = "volatile store width must be i32";
                return false;
            }
            std::string valStr, addr;
            if (!formatValue(valOp, names, valStr, err) ||
                !resolveMmioAddr(st->getPointerOperand(), names, addr, err)) {
                return false;
            }
            events.push_back("Common.MemEvent.mmioWrite " + addr + " " +
                             valStr);
            continue;
        }
        if (const auto *call = llvm::dyn_cast<llvm::CallInst>(&inst)) {
            if (!call->getType()->isVoidTy() || call->hasOperandBundles()) {
                err = "unsupported call return type or operand bundle";
                return false;
            }
            const auto *ia =
                llvm::dyn_cast<llvm::InlineAsm>(call->getCalledOperand());
            if (!ia) {
                err = "unsupported function call instruction (fail-closed)";
                return false;
            }
            if (!ia->hasSideEffects() || call->arg_size() != 0 ||
                ia->getConstraintString() != "~{memory}") {
                err = "unsupported inline asm signature: '" +
                      ia->getAsmString() + "'";
                return false;
            }
            const std::string &asmStr = ia->getAsmString();
            if (asmStr == "dsb sy") {
                events.push_back("Common.MemEvent.barrier .dsbSy");
            } else if (asmStr == "dsb ishst") {
                events.push_back("Common.MemEvent.barrier .dsbIshst");
            } else if (asmStr == "isb") {
                events.push_back("Common.MemEvent.barrier .isb");
            } else {
                err = "unsupported inline asm barrier: '" + asmStr + "'";
                return false;
            }
            continue;
        }

        err = std::string("unsupported LLVM instruction: ") +
              inst.getOpcodeName();
        return false;
    }

    os << "def " << fn.getName().str();
    for (const auto &p : params) {
        os << " (" << p.first << " : " << p.second << ")";
    }
    os << " : List Common.MemEvent :=\n";
    for (const std::string &l : lets) {
        os << l << "\n";
    }
    os << "  [";
    for (size_t i = 0; i < events.size(); i++) {
        if (i == 0) {
            os << "\n    " << events[i];
        } else {
            os << ",\n    " << events[i];
        }
    }
    if (!events.empty()) {
        os << "\n  ";
    }
    os << "]\n\n";
    return true;
}

} // namespace

int main(int argc, char **argv) {
    if (argc != 5 || std::string(argv[1]) != "--namespace") {
        std::cerr << "usage: llvm-lean --namespace <LeanNamespace> "
                  << "<input.ll> <output.lean>\n";
        return 2;
    }
    const std::string ns = argv[2];
    const std::string inPath = argv[3];
    const std::string outPath = argv[4];

    llvm::LLVMContext ctx;
    llvm::SMDiagnostic smErr;
    std::unique_ptr<llvm::Module> mod = llvm::parseIRFile(inPath, smErr, ctx);
    if (!mod) {
        smErr.print(argv[0], llvm::errs());
        return 1;
    }

    if (!mod->getModuleInlineAsm().empty()) {
        std::cerr << "llvm-lean error: module-level inline asm unsupported\n";
        return 1;
    }
    if (!mod->global_empty() || !mod->alias_empty() || !mod->ifunc_empty()) {
        std::cerr << "llvm-lean error: module globals/aliases unsupported\n";
        return 1;
    }

    std::ostringstream body;
    body << "-- Generated by tools/llvm-lean/llvm_lean.cpp from "
         << mod->getSourceFileName() << ".\n";
    body << "-- Do not edit by hand.\n\n";
    body << "import Common.MemEvent\n\n";
    body << "namespace " << ns << "\n\n";

    unsigned liftedCount = 0;
    for (const llvm::Function &fn : *mod) {
        if (fn.isDeclaration()) {
            continue;
        }
        std::string err;
        if (!liftFunction(fn, body, err)) {
            std::cerr << "llvm-lean error: " << err << "\n";
            return 1;
        }
        liftedCount++;
    }
    if (liftedCount == 0) {
        std::cerr << "llvm-lean error: no defined functions in " << inPath
                  << "\n";
        return 1;
    }

    body << "end " << ns << "\n";

    std::ofstream out(outPath, std::ios::binary | std::ios::trunc);
    if (!out) {
        std::cerr << "llvm-lean error: failed to open output " << outPath
                  << "\n";
        return 1;
    }
    out << body.str();
    out.flush();
    if (!out) {
        std::cerr << "llvm-lean error: failed writing output " << outPath
                  << "\n";
        return 1;
    }
    return 0;
}

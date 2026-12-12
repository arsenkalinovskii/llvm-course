#include "visitor.hpp"

#include "llvm/Passes/PassBuilder.h"
#include "llvm/Transforms/Utils/Mem2Reg.h"
#include "llvm/IR/Verifier.h"

#include <format>
#include <variant>
#include <utility>

LLVMVisitor::primitive_type LLVMVisitor::to_primitive_type(const std::string &ty_str)
{
    if (ty_str == "i64")
        return LLVMVisitor::primitive_type::I64;
    if (ty_str == "f64")
        return LLVMVisitor::primitive_type::F64;
    if (ty_str == "nothing")
        return LLVMVisitor::primitive_type::NOTHING;
    throw std::runtime_error("unknown type token: " + ty_str);
}

Value *LLVMVisitor::to_value(const std::string &val_str, primitive_type ty)
{
    switch (ty)
    {
    case LLVMVisitor::primitive_type::I64:
        return builder.getInt64(std::stoi(val_str));
    case LLVMVisitor::primitive_type::F64:
        return ConstantFP::get(float64Type, std::stod(val_str));
    case LLVMVisitor::primitive_type::NOTHING:
        return nullptr;
    }
}

Type *LLVMVisitor::to_llvm_type(primitive_type ty)
{
    switch (ty)
    {
    case LLVMVisitor::primitive_type::I64:
        return int64Type;
    case LLVMVisitor::primitive_type::F64:
        return float64Type;
    case LLVMVisitor::primitive_type::NOTHING:
        return nothingType;
    }
}

std::string LLVMVisitor::primitive_type_to_string(LLVMVisitor::primitive_type ty)
{
    switch (ty)
    {
    case LLVMVisitor::primitive_type::I64:
        return "i64";
    case LLVMVisitor::primitive_type::F64:
        return "f64";
    case LLVMVisitor::primitive_type::NOTHING:
        return "nothing";
    }
}

std::string LLVMVisitor::type_to_string(LLVMVisitor::type ty)
{
    return std::visit(
        [&](auto &&arg) -> std::string
        {
            using T = std::decay_t<decltype(arg)>;
            if constexpr (std::is_same_v<primitive_type, T>)
            {
                return primitive_type_to_string(arg);
            }
            else if constexpr (std::is_same_v<table_type, T>)
            {
                return std::format("{}[{}][{}]",
                                   primitive_type_to_string(arg.elem_ty),
                                   arg.height,
                                   arg.width);
            }
            else if constexpr (std::is_same_v<func_type, T>)
            {
                std::string sb;
                sb += type_to_string(arg.return_ty);
                sb += "(";
                for (size_t i = 0; i < arg.args_ty.size(); ++i)
                {
                    sb += std::format("{}{}", type_to_string(arg.args_ty[i]),
                                      i + 1 == arg.args_ty.size() ? "" : ", ");
                }
                sb += ")";
                return sb;
            }
        },
        ty);
}

void LLVMVisitor::match_types(const type &t1, const type &t2, std::size_t line)
{
    if (t1 != t2)
        throw std::runtime_error(
            "line " + std::to_string(line) + ": " +
            "type mismatch: expected " + type_to_string(t1) +
            ", actually got " + type_to_string(t2));
}

Value *LLVMVisitor::access_table(const value_t &table, Value *x, Value *y)
{
    Value *base = builder.CreateLoad(builder.getPtrTy(), table.value);
    Value *stride = builder.getInt64(std::get<table_type>(table.ty).width);
    Value *rowIdx1 = builder.CreateMul(stride, x);
    Value *idx = builder.CreateAdd(rowIdx1, y);

    return builder.CreateGEP(
        table.llvm_ty,
        base,
        {builder.getInt64(0), idx});
}

Value *LLVMVisitor::access_table(const value_t &table, const value_t &x_val, const value_t &y_val, std::size_t line)
{
    match_types(x_val.ty, type{primitive_type::I64}, line);

    match_types(y_val.ty, type{primitive_type::I64}, line);

    return access_table(table, x_val.value, y_val.value);
}

LLVMVisitor::value_t &LLVMVisitor::find_variable(const std::string &declname)
{
    for (auto it = blocks.rbegin(); it != blocks.rend(); it++)
        if (it->variables.contains(declname))
            return it->variables[declname];

    throw std::runtime_error("variable not in scope: " + declname);
}

LLVMVisitor::value_t &LLVMVisitor::find_table(const std::string &declname)
{
    value_t &table = find_variable(declname);
    if (table_type *var_ty = std::get_if<table_type>(&table.ty))
        return table;
    else
        throw std::runtime_error(
            "variable " + declname +
            " does not have table type");
}

BasicBlock *LLVMVisitor::find_label(const std::string &labelname)
{
    BasicBlock *BB = nullptr;
    for (auto it = blocks.rbegin(); it != blocks.rend(); it++)
    {
        if (it->labels.contains(labelname))
        {
            BB = it->labels[labelname];
            break;
        }
    }

    if (BB == nullptr)
        throw std::runtime_error(
            "label not in scope: " + labelname);

    return BB;
}

bool LLVMVisitor::is_comparable_ty(const type &ty)
{
    if (const primitive_type *type = std::get_if<primitive_type>(&ty))
    {
        switch (*type)
        {
        case primitive_type::I64:
            /* fallthrough */
        case primitive_type::F64:
            return true;
        default:
            return false;
        }
    }
    return false;
}

bool LLVMVisitor::is_in_global_scope()
{
    return blocks.size() == 1;
}

AllocaInst *LLVMVisitor::create_entry_alloca(Type *ty)
{
    IRBuilderBase::InsertPointGuard guard(builder);
    BasicBlock &entry = currFunc.second->getEntryBlock();
    builder.SetInsertPoint(&entry, entry.begin());
    return builder.CreateAlloca(ty, nullptr);
}

std::any LLVMVisitor::visitProgram(myLangParser::ProgramContext *context)
{
    Function *entrypoint = Function::Create(
        FunctionType::get(nothingType, false),
        Function::ExternalLinkage,
        "__entrypoint",
        module);

    staticInitBlock = BasicBlock::Create(
        ctxLLVM,
        "__entrypoint",
        entrypoint);

    callMainBlock = BasicBlock::Create(
        ctxLLVM,
        "__callmain",
        entrypoint);

    builder.SetInsertPoint(staticInitBlock);

    for (auto it : context->decl())
    {
        visitDecl(it);
    }

    builder.SetInsertPoint(staticInitBlock);
    builder.CreateBr(callMainBlock);

    // module.print(outs(), nullptr);

    if (verifyModule(module, &errs()))
        throw std::runtime_error("verify module failed");

    PassBuilder PB;

    LoopAnalysisManager LAM;
    FunctionAnalysisManager FAM;
    CGSCCAnalysisManager CGAM;
    ModuleAnalysisManager MAM;

    PB.registerModuleAnalyses(MAM);
    PB.registerCGSCCAnalyses(CGAM);
    PB.registerFunctionAnalyses(FAM);
    PB.registerLoopAnalyses(LAM);
    PB.crossRegisterProxies(LAM, FAM, CGAM, MAM);

    FunctionPassManager FPM;
    FPM.addPass(PromotePass());
    for (Function &F : module)
        if (!F.isDeclaration())
            FPM.run(F, FAM);

    return {};
}

std::any LLVMVisitor::visitDecl(myLangParser::DeclContext *context)
{
    if (auto vardecl = context->vardecl())
        visitVardecl(vardecl);
    else if (auto tabledecl = context->tabledecl())
        visitTabledecl(tabledecl);
    else if (auto funcdecl = context->funcdecl())
        visitFuncdecl(funcdecl);
    return {};
}

std::any LLVMVisitor::visitVardecl(myLangParser::VardeclContext *context)
{
    std::string declname = context->DECLNAME()->getText();
    if (curBlock->variables.contains(declname))
        throw std::runtime_error("multiple declarations of variable: " + declname);

    primitive_type ty_ = to_primitive_type(context->TYPE()->getText());
    Type *llvm_ty = to_llvm_type(ty_);
    type ty = ty_;

    value_t value = std::any_cast<value_t>(visitExpression(context->expression()));

    match_types(value.ty, ty, context->getStart()->getLine());

    if (is_in_global_scope())
    {
        auto *global = new GlobalVariable(
            module,
            llvm_ty,
            false,
            GlobalValue::InternalLinkage,
            Constant::getNullValue(llvm_ty));

        builder.CreateStore(value.value, global);

        value_t global_value = {ty, llvm_ty, global};
        curBlock->variables[declname] = global_value;
    }
    else
    {
        AllocaInst *alloca = create_entry_alloca(llvm_ty);
        builder.CreateStore(value.value, alloca);
        value_t variable = value_t{ty, llvm_ty, alloca};
        curBlock->variables[declname] = variable;
    }
    return {};
}

std::any LLVMVisitor::visitTabledecl(myLangParser::TabledeclContext *context)
{
    std::string declname = context->DECLNAME()->getText();
    if (curBlock->variables.contains(declname))
        throw std::runtime_error("multiple declarations of variable: " + declname);

    primitive_type ty = to_primitive_type(context->TYPE()->getText());
    std::int64_t height = std::stoll(context->IMM64()[0]->getText());
    if (height < 0)
        throw std::runtime_error("negative table height");
    std::int64_t width = std::stoll(context->IMM64()[1]->getText());
    if (width < 0)
        throw std::runtime_error("negative table width");

    type table_ty = table_type{ty, std::size_t(height), std::size_t(width)};

    ArrayType *tableTy = ArrayType::get(to_llvm_type(ty), height * width);

    if (is_in_global_scope())
    {
        auto *storage = new GlobalVariable(
            module, tableTy, false, GlobalValue::InternalLinkage,
            Constant::getNullValue(tableTy), declname + ".data");

        auto *ptr = new GlobalVariable(
            module, builder.getPtrTy(), false, GlobalValue::InternalLinkage,
            storage,
            declname);

        curBlock->variables[declname] = {table_ty, tableTy, ptr};
    }
    else
    {
        AllocaInst *storage = create_entry_alloca(tableTy);
        AllocaInst *slot = create_entry_alloca(builder.getPtrTy());
        builder.CreateStore(storage, slot);
        curBlock->variables[declname] = {table_ty, tableTy, slot};
    }
    return {};
}

std::any LLVMVisitor::visitFuncdecl(myLangParser::FuncdeclContext *context)
{
    std::string declname = context->DECLNAME()->getText();
    if (curBlock->variables.contains(declname))
        throw std::runtime_error("multiple declarations of variable: " + declname);

    std::vector<arg_t> args;
    args.reserve(context->arg().size());
    for (auto arg : context->arg())
    {
        args.push_back(std::any_cast<arg_t>(visitArg(arg)));
    }

    std::vector<Type *> argtypes;
    argtypes.reserve(args.size());
    for (auto arg : args)
    {
        argtypes.push_back(to_llvm_type(arg.ty));
    }

    primitive_type return_ty = to_primitive_type(context->rettype()->getText());
    Type *rettype = to_llvm_type(return_ty);

    FunctionType *funcTy = FunctionType::get(
        rettype,
        argtypes,
        false);
    Function *func = Function::Create(
        funcTy,
        Function::ExternalLinkage,
        declname,
        module);

    if (declname == mainFunc)
    {
        if (type(return_ty) != type(primitive_type::NOTHING))
            throw std::runtime_error("entry point of program should not return anything");
        if (!args.empty())
            throw std::runtime_error("entry point of program should not take any parameters");

        builder.SetInsertPoint(callMainBlock);
        builder.CreateCall(func);
        builder.CreateRetVoid();
        builder.SetInsertPoint(staticInitBlock);
    }

    std::vector<primitive_type> args_ty;
    args_ty.reserve(args.size());
    for (auto arg : args)
    {
        args_ty.push_back(arg.ty);
    }

    type ty = func_type{return_ty, args_ty};
    value_t value = {ty, funcTy, func};
    curBlock->variables[declname] = value;

    currFunc = {return_ty, func};
    builder.SetInsertPoint(BasicBlock::Create(ctxLLVM, "entry", func));

    visitBlock(context->block(), args);

    if (!builder.GetInsertBlock()->hasTerminator())
    {
        if (return_ty == primitive_type::NOTHING)
            builder.CreateRetVoid();
        else
            throw std::runtime_error("missing return statement");
    }
    builder.SetInsertPoint(staticInitBlock);
    return {};
}

std::any LLVMVisitor::visitArg(myLangParser::ArgContext *context)
{
    std::string declname = context->DECLNAME()->getText();

    primitive_type ty = to_primitive_type(context->TYPE()->getText());

    return arg_t{ty, declname};
}

std::any LLVMVisitor::visitBlock(myLangParser::BlockContext *context, const std::vector<arg_t> &args)
{
    blocks.push_back({});
    curBlock = &blocks.back();

    for (std::size_t i = 0; i < args.size(); i++)
    {
        primitive_type arg_ty = args[i].ty;
        Type *llvm_ty = to_llvm_type(arg_ty);
        Value *arg_val = currFunc.second->getArg(i);
        std::string arg_name = args[i].name;

        if (curBlock->variables.contains(arg_name))
            throw std::runtime_error("multiple declarations of argument: " + arg_name);

        AllocaInst *alloca = create_entry_alloca(llvm_ty);
        builder.CreateStore(arg_val, alloca);
        value_t variable = value_t{arg_ty, llvm_ty, alloca};
        curBlock->variables[arg_name] = variable;
    }

    for (auto stmt : context->stmt())
        if (auto label = stmt->DECLNAME())
        {
            std::string name = label->getText();
            if (curBlock->labels.contains(name))
                throw std::runtime_error("multiple declarations of label: " + name);
            curBlock->labels[name] = BasicBlock::Create(ctxLLVM, name, currFunc.second);
        }

    for (auto stmt : context->stmt())
        visitStmt(stmt);

    blocks.pop_back();
    curBlock = &blocks.back();
    return {};
}

std::any LLVMVisitor::visitStmt(myLangParser::StmtContext *context)
{
    if (auto label = context->DECLNAME())
    {
        BasicBlock *target = curBlock->labels.at(label->getText());
        if (!builder.GetInsertBlock()->hasTerminator())
            builder.CreateBr(target);
        builder.SetInsertPoint(target);
    }

    auto body = context->stmtbody();
    if (!body)
        return {};

    if (builder.GetInsertBlock()->hasTerminator())
        builder.SetInsertPoint(BasicBlock::Create(ctxLLVM, "dead", currFunc.second));

    visitStmtbody(context->stmtbody());
    return {};
}

std::any LLVMVisitor::visitStmtbody(myLangParser::StmtbodyContext *context)
{
    if (auto intrinsic = context->intrinsic())
        visitIntrinsic(intrinsic);
    else if (auto return_ = context->return_())
        visitReturn(return_);
    else if (auto block = context->block())
        visitBlock(block, {});
    else if (auto ifthen = context->ifthen())
        visitIfthen(ifthen);
    else if (auto jmpto = context->jmpto())
        visitJmpto(jmpto);
    else if (auto vardecl = context->vardecl())
        visitVardecl(vardecl);
    else if (auto tabledecl = context->tabledecl())
        visitTabledecl(tabledecl);
    else if (auto assignment = context->assignment())
        visitAssignment(assignment);
    else if (auto expression = context->expression())
        visitExpression(expression);
    else if (auto assert_ = context->assert_())
        visitAssert_(assert_);
    return {};
}

std::any LLVMVisitor::visitReturn(myLangParser::ReturnContext *context)
{
    type expected_return_ty = currFunc.first;

    if (auto expression = context->expression())
    {
        value_t return_val = std::any_cast<value_t>(visitExpression(expression));

        match_types(expected_return_ty, return_val.ty, context->getStart()->getLine());

        builder.CreateRet(return_val.value);
    }
    else
    {
        match_types(expected_return_ty, primitive_type::NOTHING, context->getStart()->getLine());
        builder.CreateRetVoid();
    }
    return {};
}

std::any LLVMVisitor::visitAssignment(myLangParser::AssignmentContext *context)
{
    value_t expr_val = std::any_cast<value_t>(visitExpression(context->expression()));
    visitLvalue(context->lvalue(), expr_val);
    return {};
}

std::any LLVMVisitor::visitLvalue(myLangParser::LvalueContext *context, value_t value)
{
    std::string declname = context->DECLNAME()->getText();

    value_t &variable = find_variable(declname);

    if (context->expression().empty())
    {
        match_types(variable.ty, value.ty, context->getStart()->getLine());
        builder.CreateStore(value.value, variable.value);
    }
    else
    {
        if (table_type *var_ty = std::get_if<table_type>(&variable.ty))
        {
            std::size_t line = context->getStart()->getLine();
            match_types(var_ty->elem_ty, value.ty, line);
            value_t x_val = std::any_cast<value_t>(visitExpression(context->expression()[0]));
            value_t y_val = std::any_cast<value_t>(visitExpression(context->expression()[1]));

            Value *ptr = access_table(variable, x_val, y_val, line);

            builder.CreateStore(value.value, ptr);
        }
        else
        {
            throw std::runtime_error(
                "variable " + declname +
                " does not have table type");
        }
    }
    return {};
}

std::any LLVMVisitor::visitExpression(myLangParser::ExpressionContext *context)
{
    value_t val1 = std::any_cast<value_t>(visitExpr0(context->expr0()));
    if (auto op0_ = context->op0())
    {
        op op0 = std::any_cast<op>(visitOp0(op0_));
        value_t val2 = std::any_cast<value_t>(visitExpression(context->expression()));

        Value *result;

        switch (op0)
        {
        case op::AND:
        {
            if (val1.ty != type{primitive_type::I64} || val2.ty != type{primitive_type::I64})
                throw std::runtime_error("operator && only supported for values of i64");

            Value *cond1 = builder.CreateICmpNE(
                val1.value,
                builder.getInt64(0));

            Value *cond2 = builder.CreateICmpNE(
                val2.value,
                builder.getInt64(0));

            result = builder.CreateZExt(
                builder.CreateAnd(cond2, cond1),
                int64Type);
            break;
        }
        default:
            throw std::runtime_error("unexpected op in expression: " + op0_->getText());
        }

        return value_t{val1.ty, val1.llvm_ty, result};
    }

    return val1;
}

std::any LLVMVisitor::visitOp0(myLangParser::Op0Context *context)
{
    std::string op_str = context->getText();
    if (op_str == "&&")
        return op::AND;
    throw std::runtime_error("unknown op0: " + op_str);
}

std::any LLVMVisitor::visitExpr0(myLangParser::Expr0Context *context)
{
    value_t val1 = std::any_cast<value_t>(visitExpr1(context->expr1()));
    if (auto op1_ = context->op1())
    {
        op op1 = std::any_cast<op>(visitOp1(op1_));
        value_t val2 = std::any_cast<value_t>(visitExpr0(context->expr0()));

        if (!is_comparable_ty(val1.ty) || !is_comparable_ty(val2.ty))
            throw std::runtime_error("operator && only supported for values of i64");

        match_types(val1.ty, val2.ty, context->getStart()->getLine());

        Value *result;
        CmpInst::Predicate predicate;

        switch (op1)
        {
        case op::LE:
        {
            switch (std::get<primitive_type>(val1.ty))
            {
            case primitive_type::I64:
            {
                predicate = CmpInst::Predicate::ICMP_SLT;
                break;
            }
            case primitive_type::F64:
            {
                predicate = CmpInst::Predicate::FCMP_OLT;
                break;
            }
            default:
                std::unreachable();
            }
            break;
        }
        case op::GEQ:
        {
            switch (std::get<primitive_type>(val1.ty))
            {
            case primitive_type::I64:
            {
                predicate = CmpInst::Predicate::ICMP_SGE;
                break;
            }
            case primitive_type::F64:
            {
                predicate = CmpInst::Predicate::FCMP_OGE;
                break;
            }
            default:
                std::unreachable();
            }
            break;
        }
        default:
            throw std::runtime_error("unexpected op in expr0: " + op1_->getText());
        }

        result = builder.CreateZExt(
            builder.CreateCmp(
                predicate,
                val2.value,
                val1.value),
            int64Type);

        return value_t{primitive_type::I64, to_llvm_type(primitive_type::I64), result};
    }

    return val1;
}

std::any LLVMVisitor::visitOp1(myLangParser::Op1Context *context)
{
    std::string op_str = context->getText();
    if (op_str == "<")
        return op::LE;
    if (op_str == ">=")
        return op::GEQ;
    throw std::runtime_error("unknown op1: " + op_str);
}

std::any LLVMVisitor::visitExpr1(myLangParser::Expr1Context *context)
{
    value_t val1 = std::any_cast<value_t>(visitExpr2(context->expr2()));
    if (auto op2_ = context->op2())
    {
        op op2 = std::any_cast<op>(visitOp2(op2_));
        value_t val2 = std::any_cast<value_t>(visitExpr1(context->expr1()));

        if (!is_comparable_ty(val1.ty) || !is_comparable_ty(val2.ty))
            throw std::runtime_error("operator && only supported for values of i64");

        match_types(val1.ty, val2.ty, context->getStart()->getLine());

        Value *result;
        Instruction::BinaryOps binop;

        switch (op2)
        {
        case op::ADD:
        {
            switch (std::get<primitive_type>(val1.ty))
            {
            case primitive_type::I64:
            {
                binop = Instruction::BinaryOps::Add;
                break;
            }
            case primitive_type::F64:
            {
                binop = Instruction::BinaryOps::FAdd;
                break;
            }
            default:
                std::unreachable();
            }
            break;
        }
        case op::SUBTRACT:
        {
            switch (std::get<primitive_type>(val1.ty))
            {
            case primitive_type::I64:
            {
                binop = Instruction::BinaryOps::Sub;
                break;
            }
            case primitive_type::F64:
            {
                binop = Instruction::BinaryOps::FSub;
                break;
            }
            default:
                std::unreachable();
            }
            break;
        }
        default:
            throw std::runtime_error("unexpected op in expr1: " + op2_->getText());
        }

        result = builder.CreateBinOp(
            binop,
            val2.value,
            val1.value);

        return value_t{val1.ty, val1.llvm_ty, result};
    }

    return val1;
}

std::any LLVMVisitor::visitOp2(myLangParser::Op2Context *context)
{
    std::string op_str = context->getText();
    if (op_str == "+")
        return op::ADD;
    if (op_str == "-")
        return op::SUBTRACT;
    throw std::runtime_error("unknown op2: " + op_str);
}

std::any LLVMVisitor::visitExpr2(myLangParser::Expr2Context *context)
{
    value_t val1 = std::any_cast<value_t>(visitExpr3(context->expr3()));
    if (auto op3_ = context->op3())
    {
        op op3 = std::any_cast<op>(visitOp3(op3_));
        value_t val2 = std::any_cast<value_t>(visitExpr2(context->expr2()));

        if (!is_comparable_ty(val1.ty) || !is_comparable_ty(val2.ty))
            throw std::runtime_error("operator && only supported for values of i64");

        match_types(val1.ty, val2.ty, context->getStart()->getLine());

        Value *result;
        Instruction::BinaryOps binop;

        switch (op3)
        {
        case op::MULTIPLY:
        {
            switch (std::get<primitive_type>(val1.ty))
            {
            case primitive_type::I64:
            {
                binop = Instruction::BinaryOps::Mul;
                break;
            }
            case primitive_type::F64:
            {
                binop = Instruction::BinaryOps::FMul;
                break;
            }
            default:
                std::unreachable();
            }
            break;
        }
        case op::DIVIDE:
        {
            switch (std::get<primitive_type>(val1.ty))
            {
            case primitive_type::I64:
            {
                binop = Instruction::BinaryOps::SDiv;
                break;
            }
            case primitive_type::F64:
            {
                binop = Instruction::BinaryOps::FDiv;
                break;
            }
            default:
                std::unreachable();
            }
            break;
        }
        default:
            throw std::runtime_error("unexpected op in expr2: " + op3_->getText());
        }

        result = builder.CreateBinOp(
            binop,
            val2.value,
            val1.value);

        return value_t{val1.ty, val1.llvm_ty, result};
    }

    return val1;
}

std::any LLVMVisitor::visitOp3(myLangParser::Op3Context *context)
{
    std::string op_str = context->getText();
    if (op_str == "*")
        return op::MULTIPLY;
    if (op_str == "/")
        return op::DIVIDE;
    throw std::runtime_error("unknown op3: " + op_str);
}

std::any LLVMVisitor::visitExpr3(myLangParser::Expr3Context *context)
{
    value_t val = std::any_cast<value_t>(visitExpr4(context->expr4()));
    op unop = op::UN_PLUS;

    if (auto op4 = context->op4())
        unop = std::any_cast<op>(visitOp4(op4));

    Value *result;

    switch (unop)
    {
    case op::UN_PLUS:
        result = val.value;
        break;
    case op::UN_MINUS:
        switch (std::get<primitive_type>(val.ty))
        {
        case primitive_type::I64:
            result = builder.CreateNeg(val.value);
            break;
        case primitive_type::F64:
            result = builder.CreateFNeg(val.value);
            break;
        default:
            std::unreachable();
        }
        break;
    default:
        throw std::runtime_error("unexpected op in expr3: " + context->op4()->getText());
    }

    return value_t{val.ty, val.llvm_ty, result};
}

std::any LLVMVisitor::visitOp4(myLangParser::Op4Context *context)
{
    std::string op_str = context->getText();
    if (op_str == "+")
        return op::UN_PLUS;
    if (op_str == "-")
        return op::UN_MINUS;
    throw std::runtime_error("unknown op4: " + op_str);
}

std::any LLVMVisitor::visitExpr4(myLangParser::Expr4Context *context)
{
    if (auto expression = context->expression())
        return visitExpression(expression);
    else
        return visitValue(context->value());
}

std::any LLVMVisitor::visitValue(myLangParser::ValueContext *context)
{
    if (auto declname_ = context->DECLNAME())
    {
        std::string declname = declname_->getText();

        value_t &variable = find_variable(declname);

        if (context->expression().empty())
        {
            if (std::get_if<table_type>(&variable.ty))
                return value_t{variable.ty, variable.llvm_ty,
                               builder.CreateLoad(builder.getPtrTy(), variable.value)};
            return value_t{variable.ty, variable.llvm_ty,
                           builder.CreateLoad(variable.llvm_ty, variable.value)};
        }
        else
        {
            if (table_type *var_ty = std::get_if<table_type>(&variable.ty))
            {
                value_t x_val = std::any_cast<value_t>(visitExpression(context->expression()[0]));
                value_t y_val = std::any_cast<value_t>(visitExpression(context->expression()[1]));

                Value *ptr = access_table(variable, x_val, y_val, context->getStart()->getLine());

                Type *llvm_ty = to_llvm_type(var_ty->elem_ty);

                Value *result = builder.CreateLoad(llvm_ty, ptr);

                return value_t{var_ty->elem_ty, llvm_ty, result};
            }
            else
            {
                throw std::runtime_error(
                    "variable " + declname +
                    " does not have table type");
            }
        }
    }
    if (auto imm64 = context->IMM64())
        return value_t{
            primitive_type::I64,
            to_llvm_type(primitive_type::I64),
            builder.getInt64(std::stoll(imm64->getText()))};
    if (auto fimmoz64 = context->FIMM64())
        return value_t{
            primitive_type::F64,
            to_llvm_type(primitive_type::F64),
            ConstantFP::get(float64Type, std::stold(fimmoz64->getText()))};
    if (auto funccall = context->funccall())
        return std::any_cast<value_t>(visitFunccall(funccall));
    std::unreachable();
}

std::any LLVMVisitor::visitFunccall(myLangParser::FunccallContext *context)
{
    std::string declname = context->DECLNAME()->getText();
    value_t &callee = find_variable(declname);
    func_type *ty = std::get_if<func_type>(&callee.ty);

    if (!ty)
        throw std::runtime_error("cannot invoke non-function object");

    std::size_t argc = context->expression().size();
    if (argc != ty->args_ty.size())
        throw std::runtime_error("function call argument count mismatch");

    std::vector<Value *> args;
    args.reserve(argc);

    for (std::size_t i = 0; i < argc; i++)
    {
        auto expression = context->expression()[i];
        value_t arg = std::any_cast<value_t>(visitExpression(expression));
        match_types(arg.ty, ty->args_ty[i], context->getStart()->getLine());
        args.push_back(arg.value);
    }

    Value *result = builder.CreateCall(static_cast<Function *>(callee.value), args);
    primitive_type ret_ty = ty->return_ty;
    Type *llvm_ty = to_llvm_type(ret_ty);

    return value_t{ret_ty, llvm_ty, result};
}

std::any LLVMVisitor::visitAssert_(myLangParser::Assert_Context *context)
{
    auto lhs_ = context->expression()[0];
    value_t lhs = std::any_cast<value_t>(visitExpression(lhs_));
    if (!is_comparable_ty(lhs.ty))
        throw std::runtime_error("assert: lhs is not comparable");

    auto rhs_ = context->expression()[1];
    value_t rhs = std::any_cast<value_t>(visitExpression(rhs_));
    if (!is_comparable_ty(rhs.ty))
        throw std::runtime_error("assert: rhs is not comparable");

    match_types(lhs.ty, rhs.ty, context->getStart()->getLine());

    Value *cmp;
    switch (std::get<primitive_type>(lhs.ty))
    {
    case primitive_type::I64:
        cmp = builder.CreateICmpEQ(lhs.value, rhs.value);
        break;
    case primitive_type::F64:
        cmp = builder.CreateFCmpOEQ(lhs.value, rhs.value);
        break;
    default:
        std::unreachable();
    }
    cmp = builder.CreateSExt(cmp, int64Type);

    antlr4::Token *start = context->getStart();
    antlr4::Token *end = context->getStop();

    std::string text = start->getInputStream()->getText(
        antlr4::misc::Interval(start->getStartIndex(), end->getStopIndex()));

    Value *line = builder.getInt64(start->getLine());
    Value *msg = builder.CreateGlobalString(text);

    builder.CreateCall(simAssertFunc, {cmp, line, msg});

    return {};
}

std::any LLVMVisitor::visitIfthen(myLangParser::IfthenContext *context)
{
    value_t expression = std::any_cast<value_t>(visitExpression(context->expression()));
    match_types(expression.ty, primitive_type::I64, context->getStart()->getLine());
    Value *cond = builder.CreateICmpNE(expression.value, builder.getInt64(0));

    Function *F = currFunc.second;
    auto block = context->block();

    BasicBlock *thenBB = BasicBlock::Create(ctxLLVM, "then", F);
    BasicBlock *afterBB = BasicBlock::Create(ctxLLVM, "after");

    builder.CreateCondBr(cond, thenBB, afterBB);

    builder.SetInsertPoint(thenBB);
    visitBlock(block, {});
    if (!builder.GetInsertBlock()->hasTerminator())
        builder.CreateBr(afterBB);

    afterBB->insertInto(F);
    builder.SetInsertPoint(afterBB);
    return {};
}

std::any LLVMVisitor::visitJmpto(myLangParser::JmptoContext *context)
{
    std::string labelname = context->DECLNAME()->getText();
    BasicBlock *dest = find_label(labelname);
    builder.CreateBr(dest);
    return {};
}

std::any LLVMVisitor::visitIntrinsic(myLangParser::IntrinsicContext *context)
{
#define VISIT_INTRINSIC(intrinsic, visitIntrinsic) \
    if (auto intrinsic = context->intrinsic())     \
        visit##visitIntrinsic(intrinsic);

    VISIT_INTRINSIC(putpixel, Putpixel)
    VISIT_INTRINSIC(fsat, Fsat)
    VISIT_INTRINSIC(fsin, Fsin)
    VISIT_INTRINSIC(flush, Flush)
    VISIT_INTRINSIC(innergrid, Innergrid)
    VISIT_INTRINSIC(hasscroll, Hasscroll)
    VISIT_INTRINSIC(getscroll, Getscroll)
    VISIT_INTRINSIC(hasclick, Hasclick)
    VISIT_INTRINSIC(getclick, Getclick)
    VISIT_INTRINSIC(ftone, Ftone)
    VISIT_INTRINSIC(exchg, Exchg)
    VISIT_INTRINSIC(int2float, Int2float)
    VISIT_INTRINSIC(float2int, Float2int)

#undef VISIT_INTRINSIC

    return {};
}

std::any LLVMVisitor::visitPutpixel(myLangParser::PutpixelContext *context)
{
    Value *args[3];
    for (std::size_t i = 0; i < sizeof(args) / sizeof(*args); i++)
    {
        value_t expression = std::any_cast<value_t>(visitExpression(context->expression()[i]));
        match_types(expression.ty, primitive_type::I64, context->getStart()->getLine());
        args[i] = builder.CreateTrunc(expression.value, builder.getInt32Ty());
    }
    builder.CreateCall(simPutPixelFunc, args);
    return {};
}

std::any LLVMVisitor::visitFsat(myLangParser::FsatContext *context)
{
    auto lvalue = context->lvalue();
    std::string declname = lvalue->getText();

    value_t &variable = find_variable(declname);

    Value *variable_value;

    if (lvalue->expression().empty())
    {
        variable_value = builder.CreateLoad(variable.llvm_ty, variable.value);
    }
    else
    {
        if (table_type *var_ty = std::get_if<table_type>(&variable.ty))
        {
            value_t x_val = std::any_cast<value_t>(visitExpression(lvalue->expression()[0]));
            value_t y_val = std::any_cast<value_t>(visitExpression(lvalue->expression()[1]));

            Value *ptr = access_table(variable, x_val, y_val, context->getStart()->getLine());

            variable_value = builder.CreateLoad(to_llvm_type(var_ty->elem_ty), ptr);
        }
        else
        {
            throw std::runtime_error(
                "variable " + declname +
                " does not have table type");
        }
    }

    Value *upperCheck = builder.CreateFCmpOGT(
        variable_value,
        ConstantFP::get(float64Type, 10.0));
    Value *upperClamped = builder.CreateSelect(
        upperCheck,
        ConstantFP::get(float64Type, 10.0),
        variable_value);
    Value *lowerCheck = builder.CreateFCmpOLT(
        upperClamped,
        ConstantFP::get(float64Type, -10.0));
    Value *result = builder.CreateSelect(
        lowerCheck,
        ConstantFP::get(float64Type, -10.0),
        upperClamped);

    visitLvalue(lvalue, value_t{primitive_type::F64, to_llvm_type(primitive_type::F64), result});

    return {};
}

std::any LLVMVisitor::visitFsin(myLangParser::FsinContext *context)
{
    value_t expression = std::any_cast<value_t>(visitExpression(context->expression()));
    match_types(expression.ty, primitive_type::F64, context->getStart()->getLine());
    auto lvalue = context->lvalue();
    Value *fsin = builder.CreateCall(simCalcSinusFunc, {builder.CreateFPTrunc(expression.value, builder.getFloatTy())});
    Value *fsin64 = builder.CreateFPExt(fsin, float64Type);
    visitLvalue(lvalue, value_t{primitive_type::F64, to_llvm_type(primitive_type::F64), fsin64});

    return {};
}

std::any LLVMVisitor::visitFlush(myLangParser::FlushContext *context)
{
    builder.CreateCall(simFlushFunc);
    return {};
}

std::any LLVMVisitor::visitInnergrid(myLangParser::InnergridContext *context)
{
    std::size_t line = context->getStart()->getLine();
    value_t &grid1 = find_table(context->lvalue()[0]->DECLNAME()->getText());
    match_types(primitive_type::F64, std::get<table_type>(grid1.ty).elem_ty, line);
    value_t &grid2 = find_table(context->lvalue()[1]->DECLNAME()->getText());
    match_types(primitive_type::F64, std::get<table_type>(grid2.ty).elem_ty, line);

    value_t x_val = std::any_cast<value_t>(visitExpression(context->expression()[0]));
    match_types(x_val.ty, primitive_type::I64, line);
    value_t y_val = std::any_cast<value_t>(visitExpression(context->expression()[1]));
    match_types(y_val.ty, primitive_type::I64, line);

    Value *x = x_val.value;
    Value *y = y_val.value;

    Value *one = builder.getInt64(1);

    Value *xp1 = builder.CreateAdd(x, one);
    Value *xm1 = builder.CreateSub(x, one);
    Value *yp1 = builder.CreateAdd(y, one);
    Value *ym1 = builder.CreateSub(y, one);

    Value *g1xy = builder.CreateLoad(float64Type, access_table(grid1, x, y));
    Value *g2xy = builder.CreateLoad(float64Type, access_table(grid2, x, y));
    Value *g1xp1y = builder.CreateLoad(float64Type, access_table(grid1, xp1, y));
    Value *g1xm1y = builder.CreateLoad(float64Type, access_table(grid1, xm1, y));
    Value *g1xyp1 = builder.CreateLoad(float64Type, access_table(grid1, x, yp1));
    Value *g1xym1 = builder.CreateLoad(float64Type, access_table(grid1, x, ym1));

    Value *timeTerm = builder.CreateFSub(
        builder.CreateFMul(
            ConstantFP::get(builder.getDoubleTy(), 2.0),
            g1xy),
        g2xy);

    Value *spaceTerm = builder.CreateFAdd(g1xp1y, g1xm1y);
    spaceTerm = builder.CreateFAdd(spaceTerm, g1xyp1);
    spaceTerm = builder.CreateFAdd(spaceTerm, g1xym1);

    spaceTerm = builder.CreateFSub(
        spaceTerm,
        builder.CreateFMul(
            ConstantFP::get(builder.getDoubleTy(), 4.0),
            g1xy));

    Value *result = builder.CreateFAdd(
        timeTerm,
        builder.CreateFMul(
            ConstantFP::get(builder.getDoubleTy(), 0.1),
            spaceTerm));

    Value *ptr = access_table(grid2, x, y);
    builder.CreateStore(result, ptr);

    return {};
}

std::any LLVMVisitor::visitHasscroll(myLangParser::HasscrollContext *context)
{
    Value *hasscroll = builder.CreateSExt(builder.CreateCall(simHasScrollFunc), int64Type);
    auto lvalue = context->lvalue();
    visitLvalue(lvalue, value_t{primitive_type::I64, to_llvm_type(primitive_type::I64), hasscroll});
    return {};
}

std::any LLVMVisitor::visitGetscroll(myLangParser::GetscrollContext *context)
{
    Value *getscroll = builder.CreateSExt(builder.CreateCall(simGetScrollFunc), int64Type);
    auto lvalue = context->lvalue();
    visitLvalue(lvalue, value_t{primitive_type::I64, to_llvm_type(primitive_type::I64), getscroll});
    return {};
}

std::any LLVMVisitor::visitHasclick(myLangParser::HasclickContext *context)
{
    Value *hasclick = builder.CreateSExt(builder.CreateCall(simHasClickFunc), int64Type);
    auto lvalue = context->lvalue();
    visitLvalue(lvalue, value_t{primitive_type::I64, to_llvm_type(primitive_type::I64), hasclick});
    return {};
}

std::any LLVMVisitor::visitGetclick(myLangParser::GetclickContext *context)
{
    Value *getclick = builder.CreateCall(simGetClickFunc);

    Value *low16 = builder.CreateAnd(
        getclick,
        ConstantInt::get(builder.getInt32Ty(), 0xFFFF));

    Value *high16 = builder.CreateLShr(
        getclick,
        ConstantInt::get(builder.getInt32Ty(), 16));

    Value *low64 = builder.CreateZExt(
        builder.CreateTrunc(low16, builder.getInt16Ty()),
        builder.getInt64Ty());

    Value *high64 = builder.CreateZExt(
        builder.CreateTrunc(high16, builder.getInt16Ty()),
        builder.getInt64Ty());

    auto lvalue1 = context->lvalue()[0];
    visitLvalue(lvalue1, value_t{primitive_type::I64, to_llvm_type(primitive_type::I64), high64});

    auto lvalue2 = context->lvalue()[1];
    visitLvalue(lvalue2, value_t{primitive_type::I64, to_llvm_type(primitive_type::I64), low64});
    return {};
}

std::any LLVMVisitor::visitFtone(myLangParser::FtoneContext *context)
{
    value_t expression = std::any_cast<value_t>(visitExpression(context->expression()));
    match_types(primitive_type::F64, expression.ty, context->getStart()->getLine());
    Value *alpha = builder.CreateFDiv(
        builder.CreateFAdd(
            expression.value,
            ConstantFP::get(float64Type, 10.0)),
        ConstantFP::get(float64Type, 20.0));

    Value *scaled = builder.CreateFMul(
        alpha,
        ConstantFP::get(float64Type, 255.0));

    Value *tone = builder.CreateFPToSI(scaled, int64Type);

    tone = builder.CreateAnd(tone, builder.getInt64(255));

    Value *r = builder.CreateShl(tone, builder.getInt64(16));
    Value *g = builder.CreateShl(tone, builder.getInt64(8));

    Value *argb = builder.CreateOr(
        builder.CreateOr(r, g),
        builder.CreateOr(tone, builder.getInt64(0xFF000000)));

    visitLvalue(context->lvalue(), value_t{primitive_type::I64, to_llvm_type(primitive_type::I64), argb});
    return {};
}

std::any LLVMVisitor::visitExchg(myLangParser::ExchgContext *context)
{
    auto lvalues = context->lvalue();

    value_t *variables[2];

    value_t variable_values[2];

    for (std::size_t i = 0; i < sizeof(variables) / sizeof(*variables); i++)
    {
        auto lvalue = lvalues[i];
        std::string declname = lvalue->getText();
        variables[i] = &find_variable(declname);

        type ty;
        Type *llvm_ty;
        Value *variable_value;

        if (lvalue->expression().empty())
        {
            ty = variables[i]->ty;
            llvm_ty = variables[i]->llvm_ty;
            if (std::get_if<table_type>(&ty))
                variable_value = builder.CreateLoad(builder.getPtrTy(), variables[i]->value);
            else
                variable_value = builder.CreateLoad(llvm_ty, variables[i]->value);
        }
        else
        {
            if (table_type *var_ty = std::get_if<table_type>(&variables[i]->ty))
            {
                value_t x_val = std::any_cast<value_t>(visitExpression(lvalue->expression()[0]));
                value_t y_val = std::any_cast<value_t>(visitExpression(lvalue->expression()[1]));

                Value *ptr = access_table(*variables[i], x_val, y_val, context->getStart()->getLine());

                variable_value = builder.CreateLoad(to_llvm_type(var_ty->elem_ty), ptr);
                ty = var_ty->elem_ty;
                llvm_ty = to_llvm_type(std::get<primitive_type>(ty));
            }
            else
            {
                throw std::runtime_error(
                    "variable " + declname +
                    " does not have table type");
            }
        }

        variable_values[i] = value_t{ty, llvm_ty, variable_value};
    }

    visitLvalue(lvalues[0], variable_values[1]);
    visitLvalue(lvalues[1], variable_values[0]);
    return {};
}

std::any LLVMVisitor::visitInt2float(myLangParser::Int2floatContext *context)
{
    value_t expression = std::any_cast<value_t>(visitExpression(context->expression()));
    match_types(primitive_type::I64, expression.ty, context->getStart()->getLine());
    Value *converted = builder.CreateSIToFP(expression.value, float64Type);
    visitLvalue(context->lvalue(), value_t{primitive_type::F64, to_llvm_type(primitive_type::F64), converted});
    return {};
}

std::any LLVMVisitor::visitFloat2int(myLangParser::Float2intContext *context)
{
    value_t expression = std::any_cast<value_t>(visitExpression(context->expression()));
    match_types(primitive_type::F64, expression.ty, context->getStart()->getLine());
    Value *converted = builder.CreateFPToSI(expression.value, int64Type);
    visitLvalue(context->lvalue(), value_t{primitive_type::I64, to_llvm_type(primitive_type::I64), converted});
    return {};
}

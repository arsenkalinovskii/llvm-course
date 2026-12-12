#include "Visitor/myLangBaseVisitor.h"

#include "llvm/IR/IRBuilder.h"
#include "llvm/IR/LLVMContext.h"
#include "llvm/IR/Module.h"

#include <map>
#include <memory>
#include <string>
#include <vector>
#include <variant>

using namespace llvm;

class LLVMVisitor : public myLangBaseVisitor
{
    enum class primitive_type
    {
        I64,
        F64,
        NOTHING
    };

    struct table_type
    {
        primitive_type elem_ty;
        std::size_t height, width;

        bool operator==(const table_type &) const = default;
    };

    struct func_type
    {
        primitive_type return_ty;
        std::vector<primitive_type> args_ty;

        bool operator==(const func_type &) const = default;
    };

    using type = std::variant<primitive_type, table_type, func_type>;

    struct value_t
    {
        type ty;
        Type *llvm_ty;
        Value *value;
    };

    struct arg_t
    {
        primitive_type ty;
        std::string name;
    };

    enum class op
    {
        AND,
        LE,
        GEQ,
        ADD,
        SUBTRACT,
        MULTIPLY,
        DIVIDE,
        UN_PLUS,
        UN_MINUS
    };

    struct block_t
    {
        std::map<std::string, value_t> variables;
        std::map<std::string, BasicBlock *> labels;
    };

    FunctionCallee simCalcSinusFunc;
    FunctionCallee simPutPixelFunc;
    FunctionCallee simFlushFunc;
    FunctionCallee simHasClickFunc;
    FunctionCallee simGetClickFunc;
    FunctionCallee simHasScrollFunc;
    FunctionCallee simGetScrollFunc;
    FunctionCallee simAssertFunc;
    std::vector<block_t> blocks;
    block_t *curBlock;
    std::size_t blockIdx;
    std::pair<primitive_type, Function *> currFunc;
    std::string mainFunc;
    BasicBlock *staticInitBlock;
    BasicBlock *callMainBlock;
    LLVMContext &ctxLLVM;
    Module &module;
    IRBuilder<> &builder;
    Type *int64Type;
    Type *nothingType;
    Type *float64Type;

    primitive_type to_primitive_type(const std::string &ty_str);
    std::string primitive_type_to_string(primitive_type ty);
    std::string type_to_string(type ty);
    Value *to_value(const std::string &val_str, primitive_type ty);
    Type *to_llvm_type(primitive_type ty);
    void match_types(const type &t1, const type &t2, std::size_t line);
    Value *access_table(const value_t &table, const value_t &x_val, const value_t &y_val, std::size_t line);
    Value *access_table(const value_t &table, Value *x, Value *y);
    value_t &find_variable(const std::string &declname);
    value_t &find_table(const std::string &declname);
    BasicBlock *find_label(const std::string &declname);
    bool is_comparable_ty(const type &ty);
    bool is_in_global_scope();
    AllocaInst *create_entry_alloca(Type *ty);

    public : LLVMVisitor(LLVMContext &ctxLLVM, IRBuilder<> &builder, Module &module, const std::string &mainFunc)
    : ctxLLVM(ctxLLVM), builder(builder), module(module), mainFunc(mainFunc)
    {
        int64Type = builder.getInt64Ty();
        nothingType = builder.getVoidTy();
        float64Type = builder.getDoubleTy();

        simCalcSinusFunc = module.getOrInsertFunction("simCalcSinus", FunctionType::get(Type::getFloatTy(ctxLLVM), {Type::getFloatTy(ctxLLVM)}, false));
        simPutPixelFunc = module.getOrInsertFunction("simPutPixel", FunctionType::get(Type::getVoidTy(ctxLLVM), {IntegerType::get(ctxLLVM, 32), IntegerType::get(ctxLLVM, 32), IntegerType::get(ctxLLVM, 32)}, false));
        simFlushFunc = module.getOrInsertFunction("simFlush", FunctionType::get(Type::getVoidTy(ctxLLVM), {}, false));
        simHasClickFunc = module.getOrInsertFunction("simHasClick", FunctionType::get(IntegerType::get(ctxLLVM, 32), {}, false));
        simGetClickFunc = module.getOrInsertFunction("simGetClick", FunctionType::get(IntegerType::get(ctxLLVM, 32), {}, false));
        simHasScrollFunc = module.getOrInsertFunction("simHasScroll", FunctionType::get(IntegerType::get(ctxLLVM, 32), {}, false));
        simGetScrollFunc = module.getOrInsertFunction("simGetScroll", FunctionType::get(IntegerType::get(ctxLLVM, 32), {}, false));

        simAssertFunc = module.getOrInsertFunction("simAssert", FunctionType::get(nothingType, {int64Type, int64Type, builder.getPtrTy()}, false));

        blocks.push_back(block_t{{{"assert", value_t {primitive_type::NOTHING, nullptr, nullptr}}}, {}});
        curBlock = &blocks.back();
    }

    std::any visitProgram(myLangParser::ProgramContext *context);
    std::any visitDecl(myLangParser::DeclContext *context);
    std::any visitVardecl(myLangParser::VardeclContext *context);
    std::any visitTabledecl(myLangParser::TabledeclContext *context);
    std::any visitFuncdecl(myLangParser::FuncdeclContext *context);
    std::any visitArg(myLangParser::ArgContext *context);
    std::any visitBlock(myLangParser::BlockContext *context, const std::vector<arg_t> &args);
    std::any visitStmt(myLangParser::StmtContext *context);
    std::any visitStmtbody(myLangParser::StmtbodyContext *context);
    std::any visitReturn(myLangParser::ReturnContext *context);
    std::any visitAssignment(myLangParser::AssignmentContext *context);
    std::any visitLvalue(myLangParser::LvalueContext *context, value_t value);
    std::any visitExpression(myLangParser::ExpressionContext *context);
    std::any visitOp0(myLangParser::Op0Context *context);
    std::any visitExpr0(myLangParser::Expr0Context *context);
    std::any visitOp1(myLangParser::Op1Context *context);
    std::any visitExpr1(myLangParser::Expr1Context *context);
    std::any visitOp2(myLangParser::Op2Context *context);
    std::any visitExpr2(myLangParser::Expr2Context *context);
    std::any visitOp3(myLangParser::Op3Context *context);
    std::any visitExpr3(myLangParser::Expr3Context *context);
    std::any visitOp4(myLangParser::Op4Context *context);
    std::any visitExpr4(myLangParser::Expr4Context *context);
    std::any visitValue(myLangParser::ValueContext *context);
    std::any visitFunccall(myLangParser::FunccallContext *context);
    std::any visitAssert_(myLangParser::Assert_Context*context);
    std::any visitIfthen(myLangParser::IfthenContext *context);
    std::any visitJmpto(myLangParser::JmptoContext *context);
    std::any visitIntrinsic(myLangParser::IntrinsicContext *context);
    std::any visitPutpixel(myLangParser::PutpixelContext *context);
    std::any visitFsat(myLangParser::FsatContext *context);
    std::any visitFsin(myLangParser::FsinContext *context);
    std::any visitFlush(myLangParser::FlushContext *context);
    std::any visitInnergrid(myLangParser::InnergridContext *context);
    std::any visitHasscroll(myLangParser::HasscrollContext *context);
    std::any visitGetscroll(myLangParser::GetscrollContext *context);
    std::any visitHasclick(myLangParser::HasclickContext *context);
    std::any visitGetclick(myLangParser::GetclickContext *context);
    std::any visitFtone(myLangParser::FtoneContext *context);
    std::any visitExchg(myLangParser::ExchgContext *context);
    std::any visitInt2float(myLangParser::Int2floatContext *context);
    std::any visitFloat2int(myLangParser::Float2intContext *context);
};
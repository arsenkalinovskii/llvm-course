#include "visitor.hpp"

#include "../App/sim.h"

#include "Visitor/myLangLexer.h"
#include "Visitor/myLangParser.h"
#include "antlr4-runtime.h"

#include "llvm/ExecutionEngine/ExecutionEngine.h"
#include "llvm/ExecutionEngine/GenericValue.h"
#include "llvm/Support/raw_ostream.h"
#include "llvm/Support/TargetSelect.h"

#include <unistd.h>

using namespace llvm;

extern "C" void simAssert(std::int64_t val, std::int64_t line, const char *text)
{
    if (val == 0)
        throw std::runtime_error(std::format("assertion failed at line {}: {}", line, text));
}

int main(int argc, const char **argv)
{
    if (argc != 2 && argc != 3)
    {
        outs() << "[ERROR] Need arguments: file with myLang and optional output "
                  "file for LLVM IR\n";
        return 1;
    }
    bool interpretMode = (argc == 2);

    std::ifstream stream;
    stream.open(argv[1]);
    if (!stream.is_open())
    {
        errs() << "[ERROR] Cannot open file: " << argv[1] << "\n";
        return 1;
    }

    antlr4::ANTLRInputStream input(stream);

    myLangLexer lexer(&input);

    antlr4::CommonTokenStream tokens(&lexer);

    myLangParser parser(&tokens);

    LLVMContext context;
    Module *module = new Module("top", context);
    IRBuilder<> builder(context);

    LLVMVisitor visitor(context, builder, *module, "app");
    visitor.visitProgram(parser.program());
    if (parser.getNumberOfSyntaxErrors() != 0)
    {
        outs() << "program has syntax errors\n";
        return -1;
    }

    Function *appFunc = module->getFunction("__entrypoint");
    if (appFunc == nullptr)
    {
        outs() << "Can't find __entrypoint function\n";
        return -1;
    }

    if (interpretMode)
    {
        outs() << "\n#[Running code]\n";
        InitializeNativeTarget();
        InitializeNativeTargetAsmPrinter();

        ExecutionEngine *ee = EngineBuilder(std::unique_ptr<Module>(module)).create();
        ee->InstallLazyFunctionCreator([](const std::string &fnName) -> void *
                                       {
		if (fnName == "simFlush") {
			return reinterpret_cast<void *>(simFlush);
		}
		if (fnName == "simPutPixel") {
			return reinterpret_cast<void *>(simPutPixel);
		}
		if (fnName == "simHasClick") {
			return reinterpret_cast<void *>(simHasClick);
		}
		if (fnName == "simGetClick") {
			return reinterpret_cast<void *>(simGetClick);
		}
		if (fnName == "simHasScroll") {
			return reinterpret_cast<void *>(simHasScroll);
		}
		if (fnName == "simGetScroll") {
			return reinterpret_cast<void *>(simGetScroll);
		}
		if (fnName == "simCalcSinus") {
			return reinterpret_cast<void *>(simCalcSinus);
		}
        if (fnName == "simAssert") {
            return reinterpret_cast<void *>(simAssert);
        }
		return nullptr; });

        ee->finalizeObject();

        simInit();

        outs() << "#[Code run]\n";
        ArrayRef<GenericValue> noargs;
        ee->runFunction(appFunc, noargs);
        outs() << "#[Code finish]\n";

        simExit();
        return EXIT_SUCCESS;
    }
    else
    {
        outs() << "[OUTPUT] " << argv[2] << "\n";
        std::error_code EC;
        raw_fd_ostream OutputFile(argv[2], EC);
        if (!EC)
        {
            module->print(OutputFile, nullptr);
        }
    }

    return 0;
}
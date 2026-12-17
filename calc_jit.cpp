/**
 * Copyright (c) Jon Rowlett. All rights reserved.
 * @file calc_jit.cpp
 * Implementation of the calc_jit class.
 */
#include "calcdemo.hpp"

using namespace std;
using namespace llvm;
using namespace llvm::orc;
using namespace calc;

calc_jit::calc_jit(
    unique_ptr<ExecutionSession>&& es,
    JITTargetMachineBuilder jtmb, 
    DataLayout dl)
: _es(std::move(es)), 
    _dl(std::move(dl)),
    _mangle(*this->_es, this->_dl),
    _object_layer(
        *this->_es,
        [](const MemoryBuffer &) {
            return std::make_unique<SectionMemoryManager>();
        }),
    _compile_layer(
        *this->_es,
        _object_layer,
        std::make_unique<ConcurrentIRCompiler>(std::move(jtmb))),
        _main_jd(this->_es->createBareJITDylib("<main>"))
{
    _main_jd.addGenerator(
        cantFail(DynamicLibrarySearchGenerator::GetForCurrentProcess(
            _dl.getGlobalPrefix())));
    auto *listener = llvm::JITEventListener::createGDBRegistrationListener();
    _object_layer.registerJITEventListener(*listener);   
    if (jtmb.getTargetTriple().isOSBinFormatCOFF())
    {
        _object_layer.setOverrideObjectFlagsWithResponsibilityFlags(true);
        _object_layer.setAutoClaimResponsibilityForObjectSymbols(true);
    }
}

calc_jit::~calc_jit()
{
    if (auto err = _es->endSession())
    {
        _es->reportError(std::move(err));
    }
}

Expected<std::unique_ptr<calc_jit>> calc_jit::create()
{
    auto epc = SelfExecutorProcessControl::Create();
    if (!epc)
    {
        return epc.takeError();
    }

    auto es = std::make_unique<ExecutionSession>(std::move(*epc));

    JITTargetMachineBuilder jtmb(
        es->getExecutorProcessControl().getTargetTriple());

    auto dl = jtmb.getDefaultDataLayoutForTarget();
    if (!dl)
    {
        return dl.takeError();
    }

    return std::make_unique<calc_jit>(
        std::move(es), 
        std::move(jtmb),
        std::move(*dl));
}

Error calc_jit::add_module(
    ThreadSafeModule tsm, 
    ResourceTrackerSP rt) 
{
    if (!rt)
    {
        rt = _main_jd.getDefaultResourceTracker();
    }

    return _compile_layer.add(rt, std::move(tsm));
}

Expected<ExecutorSymbolDef> calc_jit::lookup(StringRef name)
{
    return _es->lookup({&_main_jd}, _mangle(name.str()));
}
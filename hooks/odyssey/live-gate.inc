    ComPtr<ID3D11Buffer> prior;
    ComPtr<ID3D11ShaderResourceView> priorView;
    ComPtr<ID3D11ComputeShader> validateReset;
    HMODULE module{};
    decltype(&NVSDK_NGX_D3D11_EvaluateFeature) evaluate{};
    LARGE_INTEGER frequency{};
    NVSDK_NGX_Parameter *params{};
    NVSDK_NGX_Handle *feature{};
    ComPtr<ID3D11DeviceContext> owner;
    ComPtr<ID3D11ComputeShader> validate,convert,selectOutput;
    ComPtr<ID3D11VertexShader> vs;
    ComPtr<ID3D11PixelShader> ps;
    ComPtr<ID3D11Buffer> flag,brightness;
    ComPtr<ID3D11UnorderedAccessView> flagView;
    ComPtr<ID3D11ShaderResourceView> hud,nativeView,fxView,sceneView,altView,actualView;
    ComPtr<ID3D11RenderTargetView> altTarget;
    ComPtr<ID3D11SamplerState> sampler;
    ComPtr<ID3D11Texture2D> bad;
    metalscaler::History history;
    ComPtr<ID3D11Buffer> status;
    #define ngx(name) reinterpret_cast<decltype(&NVSDK_NGX_D3D11_##name)>(GetProcAddress(module,"NVSDK_NGX_D3D11_" #name))
    void releaseFeature() {
        if(owner && flagView) invalidateTicket(owner.Get());
        if(feature) ngx(ReleaseFeature)(feature);
        if(params) ngx(DestroyParameters)(params);
        evaluate=nullptr;
        if(module) FreeLibrary(module);
        feature=nullptr;
        params=nullptr;
        module=nullptr;
        owner.Reset();
        history={};
    }
    void start(ID3D11DeviceContext *ctx) {
        owner=ctx;
        auto d=device.Get();
        module=LoadLibraryW(L"nvngx.dll");
        if(!module || !ngx(Init) || !ngx(GetCapabilityParameters) || !ngx(CreateFeature) ||
           !ngx(EvaluateFeature) || !ngx(ReleaseFeature) || !ngx(DestroyParameters))
            throw std::runtime_error("NGX exports");
        if(ngx(Init)(0,L"C:\\",d,nullptr,NVSDK_NGX_Version_API)!=1 ||
           ngx(GetCapabilityParameters)(&params)!=1) throw std::runtime_error("NGX init");
        auto p=reinterpret_cast<NVNGXParameter*>(params);
        p->Set("Width",inputWidth);
        p->Set("Height",inputHeight);
        p->Set("OutWidth",1920u);
        p->Set("OutHeight",1080u);
        p->Set("PerfQualityValue",2);
        p->Set("DLSS.Feature.Create.Flags",11);
        if(ngx(CreateFeature)(ctx,NVSDK_NGX_Feature_SuperSampling,params,&feature)!=1)
            throw std::runtime_error("NGX create");
        p->Set("Color",color.tex.Get());p->Set("Depth",depth.tex.Get());
        p->Set("MotionVectors",motion.tex.Get());
        p->Set("Output",fx.tex.Get());
        p->Set("DLSS.Render.Subrect.Dimensions.Width",inputWidth);
        p->Set("DLSS.Render.Subrect.Dimensions.Height",inputHeight);
        p->Set("MV.Scale.X",1.f);p->Set("MV.Scale.Y",1.f);
        p->Set("DLSS.Pre.Exposure",1.f);
        evaluate=ngx(EvaluateFeature);
        QueryPerformanceFrequency(&frequency);
        char path[MAX_PATH]={};
        if(GetModuleFileNameA(module,path,sizeof(path)))log(path);
        auto compile=[](const char *name,const char *profile) {
            ComPtr<ID3DBlob> blob;
            check(D3DCompile(gateShader,sizeof(gateShader)-1,nullptr,nullptr,nullptr,name,profile,0,0,&blob,nullptr),"gate compile");
            return blob;
        };
        auto cs=[&](const char *name,ComPtr<ID3D11ComputeShader> &shader) {
            auto b=compile(name,"cs_5_0");
            check(d->CreateComputeShader(b->GetBufferPointer(),b->GetBufferSize(),nullptr,&shader),"gate shader");
        };
        cs("validateReset",validateReset);cs("validate",validate);
        D3D11_BUFFER_DESC desc{};
        desc.ByteWidth=68;
        desc.BindFlags=D3D11_BIND_UNORDERED_ACCESS|D3D11_BIND_SHADER_RESOURCE;
        desc.MiscFlags=D3D11_RESOURCE_MISC_BUFFER_STRUCTURED;
        desc.StructureByteStride=4;
        check(d->CreateBuffer(&desc,nullptr,&flag),"gate flag");
        check(d->CreateBuffer(&desc,nullptr,&prior),"prior validation");
        check(d->CreateShaderResourceView(prior.Get(),nullptr,&priorView),"prior SRV");
        check(d->CreateUnorderedAccessView(flag.Get(),nullptr,&flagView),"gate flag view");
        check(d->CreateShaderResourceView(fx.tex.Get(),nullptr,&fxView),"FX SRV");
        check(d->CreateShaderResourceView(flag.Get(),nullptr,&statusView),"status SRV");
        ComPtr<ID3DBlob> code,errors;
        auto hr=D3DCompile(consumerShader,sizeof(consumerShader)-1,nullptr,nullptr,nullptr,"composite","ps_5_0",0,0,&code,&errors);
        if(errors)log(static_cast<const char*>(errors->GetBufferPointer()));
        check(hr,"consumer compile");
        check(d->CreatePixelShader(code->GetBufferPointer(),code->GetBufferSize(),nullptr,&consumer),"consumer");
    }
    void submit(ID3D11DeviceContext *ctx,bool execute=true) {
        ComPtr<ID3D11CommandList> list;
        check(deferred->FinishCommandList(FALSE,&list),"gate list");
        if(execute)ctx->ExecuteCommandList(list.Get(),TRUE);
    }
    // Bounded lab mode. One ticket per capture epoch. Never infer freshness
    // from a success code, nor reuse a ticket between recordings.
    ComPtr<ID3D11PixelShader> consumer;
    ComPtr<ID3D11ShaderResourceView> statusView;
    IDXGISwapChain* stream{}; // identity only, accessed while inside swap callback
    uintptr_t expectedRT{};
    uint64_t selected{},attempted{};
    bool evaluated{},resetNow{};
    void invalidateTicket(ID3D11DeviceContext *ctx) {
        const UINT zero[4]={};
        ctx->ClearUnorderedAccessViewUint(flagView.Get(),zero);
    }
    void stampProducer(ID3D11DeviceContext *ctx) {
        const UINT ticket[17]={0,0,UINT(recorded)};
        ctx->UpdateSubresource(flag.Get(),0,nullptr,ticket,0,0);
    }
    bool recordConsumer(api::command_list *commands,uint64_t epoch,unsigned vertices,unsigned instances,unsigned first,unsigned base){
        if(!armed || stopped || failed || !feature || !epoch || epoch>UINT_MAX ||
            sdrList!=commands || selected==epoch || sceneEpoch!=epoch ||
            !expectedRT || expectedRT!=uintptr_t(sdrResource.Get()) ||
            !metalscaler::odyssey70Composite(0x1416ca7a,vertices,instances,first,base,{1344,756},{1920,1080})){reason=1;return bool(0);}
        auto *ctx=reinterpret_cast<ID3D11DeviceContext*>(commands->get_native());
        if(ctx->GetType()!=D3D11_DEVICE_CONTEXT_DEFERRED){reason=2;return bool(0);}
        ComPtr<ID3D11PixelShader> stock;
        ctx->PSGetShader(&stock,nullptr,nullptr);
        ComPtr<ID3D11RenderTargetView> rt;
        ComPtr<ID3D11DepthStencilView> z;
        ctx->OMGetRenderTargets(1,&rt,&z);
        if(!stock || !rt || z){reason=3;return bool(0);}
        ComPtr<ID3D11Resource> res;
        rt->GetResource(&res);
        if(res.Get()!=sdrResource.Get()){reason=4;return bool(0);}
        ComPtr<ID3D11ShaderResourceView> ui,sceneSRV,oldFX,oldProof;
        ctx->PSGetShaderResources(85,1,&ui);
        ctx->PSGetShaderResources(86,1,&sceneSRV);
        ctx->PSGetShaderResources(87,1,&oldFX);
        ctx->PSGetShaderResources(88,1,&oldProof);
        if(!ui || !sceneSRV){reason=5;return bool(0);}
        {
            std::lock_guard g(lock);
            auto it=shaders.find(uintptr_t(stock.Get()));
            auto u=catalog.resolve(uintptr_t(ui.Get())),s=catalog.resolve(uintptr_t(sceneSRV.Get()));
            if(it==shaders.end() || it->second!=0x1416ca7a || !u || !s ||
               u->generation!=views[0] || s->generation!=views[5]){reason=6;return bool(0);}
        }
        ComPtr<ID3D11Buffer> old;
        ctx->PSGetConstantBuffers(13,1,&old);
        if(old){reason=7;return bool(0);} // no ranged CB restoration needed
        const UINT data[]={UINT(epoch),0,0,0};
        D3D11_BUFFER_DESC b{};b.ByteWidth=16;b.BindFlags=D3D11_BIND_CONSTANT_BUFFER;b.Usage=D3D11_USAGE_IMMUTABLE;
        D3D11_SUBRESOURCE_DATA init{data,0,0};
        ComPtr<ID3D11Buffer> ticket;
        if(FAILED(device->CreateBuffer(&b,&init,&ticket))){reason=8;return bool(0);}
        ID3D11ShaderResourceView* extra[]={fxView.Get(),statusView.Get()};
        ID3D11ShaderResourceView* restore[]={oldFX.Get(),oldProof.Get()};
        ctx->PSSetShaderResources(87,2,extra);
        ctx->PSSetConstantBuffers(13,1,ticket.GetAddressOf());
        ctx->PSSetShader(consumer.Get(),nullptr,0);
        ctx->Draw(vertices,first);
        ctx->PSSetShader(stock.Get(),nullptr,0);
        ctx->PSSetConstantBuffers(13,1,old.GetAddressOf());
        ctx->PSSetShaderResources(87,2,restore);
        invalidateTicket(ctx);
        selected=epoch;
        return true;
    }
    void produce(ID3D11DeviceContext *ctx,uint64_t epoch){
        observed=epoch;
        const int phase=metalscaler::jitterPhase(jx,jy);
        auto route=transition.observe({epoch,phase,depthTerms,{views[1],views[2]},{views[3],views[4]}});
        bool hold=route!=metalscaler::Route::resume && route!=metalscaler::Route::steady;
        if(hold || route==metalscaler::Route::resume)feedback.breakStream();
        if(previousRoute!=int(route) || epoch%120==0 || (!hold && feedback.reset(epoch))){
            char msg[320];std::snprintf(msg,sizeof(msg),"transition epoch=%llu route=%d phase=%d depth=%g,%g,%g,%g in=%llu,%llu out=%llu,%llu hold=%d reset=%d",
                epoch,int(route),phase,depthTerms[0],depthTerms[1],depthTerms[2],depthTerms[3],
                views[1],views[2],views[3],views[4],hold,!hold && feedback.reset(epoch));log(msg);
        }
        previousRoute=int(route);
        if(hold){invalidateTicket(ctx);++nativeHolds;return;}
        attempted=epoch;
        auto &receipt=receipts[epoch%16];
        if(receipt.epoch || pendingCount>=16)throw std::runtime_error("receipt overflow");
        resetNow=feedback.reset(epoch);
        evaluated=false;
        normalize(ctx);
        const float sentinel[]={-4,-4,-4,-4};
        ctx->ClearUnorderedAccessViewFloat(fx.uav.Get(),sentinel);
        {
            auto p=reinterpret_cast<NVNGXParameter*>(params);
            p->Set("Jitter.Offset.X",jx);p->Set("Jitter.Offset.Y",jy);
            p->Set("Reset",int(resetNow));
            LARGE_INTEGER begin{},end{};
            bool sample=epoch%60==0;
            if(sample)QueryPerformanceCounter(&begin);
            evaluated=evaluate(ctx,feature,params,nullptr)==1;
            if(sample && frequency.QuadPart){
                QueryPerformanceCounter(&end);
                char msg[160];
                std::snprintf(msg,sizeof(msg),"NGX epoch=%llu eval=%d submit_us=%.3f",epoch,evaluated,
                    1e6*double(end.QuadPart-begin.QuadPart)/frequency.QuadPart);
                log(msg);
            }
        }
        if(evaluated){
            deferred->CSSetShader(resetNow?validateReset.Get():validate.Get(),nullptr,0);
            deferred->CSSetShaderResources(3,1,source[3].GetAddressOf());
            deferred->CSSetShaderResources(4,1,source[4].GetAddressOf());
            if(!resetNow)deferred->CSSetShaderResources(2,1,priorView.GetAddressOf());
            deferred->CSSetShaderResources(0,1,fxView.GetAddressOf());
            deferred->CSSetUnorderedAccessViews(1,1,flagView.GetAddressOf(),nullptr);
            deferred->Dispatch(120,135,1);
            submit(ctx);
        }
        // Preserve validation before the deferred consumer clears its ticket.
        ctx->CopyResource(prior.Get(),flag.Get());
        ctx->CopyResource(receipt.data.Get(),flag.Get());
        receipt.epoch=epoch;receipt.resumed=resetNow;
        pendingSlots[(pendingHead+pendingCount)%16]=unsigned(epoch%16);
        ++pendingCount;
        feedback.submit(epoch);
    }
    #undef ngx

#include "feedback.hpp"
static const char consumerShader[]=R"shader(// Validate scene on the GPU. Producer issues a generation once, consumer retires it.
Texture2D<float4> outputFX : register(t87);
StructuredBuffer<uint> status : register(t88);
Texture2D<float4> hud : register(t85);
Texture2D<float4> scene : register(t86);
SamplerState linearClamp : register(s2);
cbuffer UI : register(b6) { float brightness; };
cbuffer Generation : register(b13) { uint generation; };
float4 composite(float4 pos:SV_Position,float2 uv:TEXCOORD0):SV_Target {
    float4 native=scene.Sample(linearClamp,uv);
    float4 ui=hud.Sample(linearClamp,uv);
    if(generation!=0 && status[2]==generation && !status[0] && status[1]==16200) {
        float3 c=saturate(outputFX.Load(int3(uint2(pos.xy),0)).rgb);
        native.rgb=lerp(12.92*c,1.055*pow(c,1.0/2.4)-0.055,step(.0031308,c));
    }
    float4 result=mad(1-ui.a,native,ui);
    result.rgb=exp2(log2(abs(result.rgb))*brightness);
    return result;
}
)shader";
// Only "visible" selects replacement. An optional "arm" burst samples before
// delivery. Recorded inputs and the verified RT0 belong to the same epoch.
struct Shadow {
    static constexpr const char *marker="C:/MetalScalerTiles/visible";
    static constexpr bool framegen=false;
#ifdef MS_SCALE70
    static constexpr unsigned inputWidth=1128,inputHeight=640,sceneWidth=1344,sceneHeight=756;
    ComPtr<ID3D11ShaderResourceView> stockScene, fullScene;
    ComPtr<ID3D11RenderTargetView> fullTarget;
    ComPtr<ID3D11SamplerState> linearClamp;
#else
    static constexpr unsigned inputWidth=1608,inputHeight=904,sceneWidth=1920,sceneHeight=1080;
#endif
    // Our diagnostic deferred list can re-enter close and destroy callbacks.
    std::recursive_mutex guard;
    bool visible=false;
    bool failed{};
    unsigned routedCount{};
    std::uint64_t resolve{},sceneGeneration{};
    ComPtr<ID3D11RenderTargetView> target;
    ComPtr<ID3D11ShaderResourceView> reconstructed;
    ComPtr<ID3D11VertexShader> vertex;
    ComPtr<ID3D11PixelShader> route;
    ComPtr<ID3D11BlendState> rgbOnly;
    ComPtr<ID3D11DeviceContext> deferred;
    bool sampling{};
    ComPtr<ID3D11Texture2D> scene;
    ComPtr<ID3D11Texture2D> extras[5];
    std::uint64_t views[6]{};
    ComPtr<ID3D11Resource> pending[3];
    api::command_list *resolveList{},*sdrList{};
    std::uint64_t historyDone{},sdrDone{},sdrView{};
    ComPtr<ID3D11Resource> sdrResource;
    ComPtr<ID3D11Texture2D> presentReadback;
    Output actual{{},{},{},"actual",4},result{{},{},{},"route",4},fx{{},{},{},"fx",8};
    Output candidate{{},{},{},"candidate",4},alternate{{},{},{},"alternate",4};
    void abandon(api::command_list *list) {
        if (list == resolveList) {
            resolveList = nullptr;
            pending[0].Reset();
            pending[1].Reset();
            invalid = true;
        }
        if (list == sdrList) {
            sdrList = nullptr;
            pending[2].Reset();
            invalid = true;
        }
    }
    void finish(api::command_list *list, std::uint64_t &history, std::uint64_t &sdr) {
        if (!armed || stopped || failed || (list!=resolveList && list!=sdrList)) return;
        auto *ctx=reinterpret_cast<ID3D11DeviceContext *>(list->get_native());
        if (list==resolveList) {
            for(unsigned i=0;i<2;++i) {

                pending[i].Reset();
            }
            stampProducer(ctx);
            resolveList=nullptr;
            history=historyDone=recorded;
        }
        if (list==sdrList) {

            pending[2].Reset();
            sdrList=nullptr;
            sdr=sdrDone=sceneEpoch;
        }
    }
    void snapshot(ID3D11DeviceContext *ctx, unsigned slot, const metalscaler::ViewCatalog<ViewInfo>::Snapshot &v) {
        const auto &info=v.info;
        if(!v.generation || !v.resource || info.mip || info.layer || info.samples!=1 || info.levels!=1 ||
           info.width!=(slot==0?1920:sceneWidth) || info.height!=(slot==0?1080:sceneHeight) ||
           info.format!=(slot==2||slot==4?61u:28u) || info.format!=info.allocation)
            throw std::runtime_error("diagnostic input geometry");
        views[slot]=v.generation;
    }
    uint64_t sceneEpoch{},observed{},activation{};
    metalscaler::Transition transition;
    std::array<float,4> depthTerms{};
    int previousRoute=-1;
    unsigned nativeHolds{};

    ComPtr<ID3D11Device> device;
    ComPtr<ID3D11DeviceContext> captureOwner;
    ComPtr<ID3D11ComputeShader> shader;
    ComPtr<ID3D11Texture2D> input[3];
    ComPtr<ID3D11Buffer> cb[3];
    ComPtr<ID3D11ShaderResourceView> source[6];
    Output color{{},{},{},"color",8},depth{{},{},{},"depth",4},motion{{},{},{},"motion",4};
    struct Readback {
        ComPtr<ID3D11Texture2D> texture,reference;
        ComPtr<ID3D11Query> event;
        unsigned frame{};
    } slots[4];
    std::array<std::uint32_t,4> sequence{};
    unsigned count{},sent{},tries{};
    std::uint64_t recorded{},last{};
    float jx{},jy{};
    bool armed{},invalid{},stopped{};
    static constexpr UINT sizes[]={1152,256,128};
    void setup(ID3D11DeviceContext *ctx) {
        captureOwner=ctx;
        ctx->GetDevice(device.GetAddressOf());


        ComPtr<ID3DBlob> code,errors;
        auto hr=D3DCompile(normalizeSource,sizeof(normalizeSource)-1,"odyssey",nullptr,nullptr,
                            "normalizeInputs","cs_5_0",D3DCOMPILE_OPTIMIZATION_LEVEL3,0,&code,&errors);
        if (FAILED(hr) && errors) log(static_cast<const char *>(errors->GetBufferPointer()));
        check(hr,"Odyssey CS compile");
        check(device->CreateComputeShader(code->GetBufferPointer(),code->GetBufferSize(),nullptr,&shader),"Odyssey CS");
        for (unsigned i=0;i<3;++i) {
            auto t=textureDesc(inputWidth,inputHeight,i==2?DXGI_FORMAT_R32_FLOAT:DXGI_FORMAT_R8G8B8A8_UNORM,D3D11_BIND_SHADER_RESOURCE);
            check(device->CreateTexture2D(&t,nullptr,&input[i]),"snapshot");
            check(device->CreateShaderResourceView(input[i].Get(),nullptr,&source[i]),"snapshot SRV");
            D3D11_BUFFER_DESC b{}; b.ByteWidth=sizes[i]; b.BindFlags=D3D11_BIND_SHADER_RESOURCE;
            check(device->CreateBuffer(&b,nullptr,&cb[i]),"snapshot constants");
            D3D11_SHADER_RESOURCE_VIEW_DESC s{};
            s.Format=DXGI_FORMAT_R32G32B32A32_FLOAT; s.ViewDimension=D3D11_SRV_DIMENSION_BUFFER;
            s.Buffer.NumElements=sizes[i]/16;
            check(device->CreateShaderResourceView(cb[i].Get(),&s,&source[i+3]),"snapshot constants SRV");
        }
        color.create(device.Get(),inputWidth,inputHeight,DXGI_FORMAT_R16G16B16A16_FLOAT);
        depth.create(device.Get(),inputWidth,inputHeight,DXGI_FORMAT_R32_FLOAT);
        motion.create(device.Get(),inputWidth,inputHeight,DXGI_FORMAT_R16G16_FLOAT);
        check(device->CreateDeferredContext(0,&deferred),"Odyssey deferred context");

        fx.create(device.Get(),1920,1080,DXGI_FORMAT_R16G16B16A16_FLOAT,D3D11_BIND_RENDER_TARGET);
        log("[MetalScaler TAA] capture ready");
    }
    void capture(api::command_list *commands,std::uint64_t epoch,const DrawState &state,
                 const std::array<metalscaler::ViewCatalog<ViewInfo>::Snapshot,10>& v) {
        std::unique_lock scoped(guard,std::try_to_lock);
        if (!scoped || !armed || failed || (stopped && !visible)) return;
        if (state.shader==0x1416ca7a) {
            const auto &d=v[1].info;
            if (!v[1].generation || d.width!=sceneWidth || d.height!=sceneHeight || d.samples!=1 || d.mip ||
                d.layer || d.format!=28 || d.allocation!=28 || d.levels!=1) return;
            auto *ctx=reinterpret_cast<ID3D11DeviceContext *>(commands->get_native());
            ComPtr<ID3D11Device> dev;
            ctx->GetDevice(&dev);
            if (dev.Get()!=device.Get() || ctx->GetType()!=D3D11_DEVICE_CONTEXT_DEFERRED) return;
            if (visible) {
                if (sceneEpoch==epoch || !state.ps[86].handle || !v[0].generation ||
                    v[0].generation==v[1].generation) {invalid=true;return;}
                sceneGeneration=v[1].generation;
                sceneEpoch=epoch;return;
            }

            auto &o=v[7].info;
            if (!v[7].generation || o.width!=1920 || o.height!=1080 || o.format!=28 ||
                o.allocation!=28 || o.mip || o.samples!=1 || o.levels!=1 || sdrList) {
                char msg[180];
                std::snprintf(msg,sizeof(msg),"SDR target unsupported gen=%llu %ux%u format=%u allocation=%u",
                    v[7].generation,o.width,o.height,o.format,o.allocation);
                log(msg);failed=true;return;
            }
            if (!feedback.submitted) {
                char msg[180];
                std::snprintf(msg,sizeof(msg),"SDR target gen=%llu %ux%u format=%u allocation=%u",
                    v[7].generation,o.width,o.height,o.format,o.allocation);
                log(msg);
            }
            sdrView=v[7].generation;
            sdrResource=reinterpret_cast<ID3D11Resource *>(v[7].resource);
            sdrList=commands;
            pending[2]=reinterpret_cast<ID3D11Resource *>(v[7].resource);
            snapshot(ctx,0,v[0]);
            views[5]=v[1].generation;

            sceneEpoch=epoch;return;
        }
        if (state.shader!=0xfe20a993) return;
        if (recorded==epoch) {invalid=true;return;}
        recorded=epoch;invalid=true;
        const auto &c=state.psConstants[6];
        auto it=odysseyConstants.find(c.buffer.handle);
        if (it==odysseyConstants.end() || it->second.epoch!=epoch ||
            it->second.recordingThread!=GetCurrentThreadId() || state.hasDSV ||
            state.depthState.DepthEnable || state.depthState.StencilEnable ||
            state.viewport.width!=sceneWidth || state.viewport.height!=sceneHeight) return;
        auto &a=it->second.sample;
        if (a.low.width!=inputWidth || a.low.height!=inputHeight || a.full.width!=sceneWidth || a.full.height!=sceneHeight ||
            a.isolation!=1 || std::abs(a.jitter.x)>.5f || std::abs(a.jitter.y)>.5f) return;
        auto *ctx=reinterpret_cast<ID3D11DeviceContext *>(commands->get_native());
        if (ctx->GetType()!=D3D11_DEVICE_CONTEXT_DEFERRED) return;
        ComPtr<ID3D11Device> dev;
        ctx->GetDevice(&dev);
        if (dev.Get()!=device.Get()) return;
        for (unsigned i=0;i<3;++i) {
            const auto &d=v[i].info;
            if (!v[i].generation || d.width!=inputWidth || d.height!=inputHeight || d.samples!=1 || d.mip ||
                d.levels!=1 || d.layer || d.layers!=1 || d.format!=(i==2?41u:28u) || d.format!=d.allocation) return;
            auto &r=state.psConstants[2*i+2];
            if (!r.buffer.handle || r.offset>65536-sizes[i] || r.size<sizes[i]) return;
            D3D11_BUFFER_DESC b{};
            reinterpret_cast<ID3D11Buffer *>(r.buffer.handle)->GetDesc(&b);
            if (b.ByteWidth<r.offset+sizes[i] || !(b.BindFlags&D3D11_BIND_CONSTANT_BUFFER)) return;
        }
        for (unsigned i=0;i<3;++i) {
            ctx->CopySubresourceRegion(input[i].Get(),0,0,0,0,reinterpret_cast<ID3D11Resource *>(v[i].resource),0,nullptr);
            auto &r=state.psConstants[2*i+2];
            D3D11_BOX box{UINT(r.offset),0,0,UINT(r.offset)+sizes[i],1,1};
            ctx->CopySubresourceRegion(cb[i].Get(),0,0,0,0,reinterpret_cast<ID3D11Resource *>(r.buffer.handle),0,&box);
        }
        if (!v[7].generation || !v[8].generation || !v[9].generation ||
            v[7].generation==v[8].generation || v[7].generation==v[9].generation ||
            v[7].info.format!=28 || v[7].info.width!=sceneWidth || v[7].info.height!=sceneHeight) return;
        if (visible) {
            const auto &rt=v[7].info;
            if (rt.allocation!=28 || rt.mip || rt.layer || rt.samples!=1 || rt.levels!=1 ||
                !state.outputs[0].handle) return;
            target=reinterpret_cast<ID3D11RenderTargetView *>(state.outputs[0].handle);
        }
        snapshot(ctx,1,v[4]);
        snapshot(ctx,2,v[5]);
        if (resolveList) {failed=true;return;}
        resolveList=commands;
        pending[0]=reinterpret_cast<ID3D11Resource *>(v[8].resource);
        pending[1]=reinterpret_cast<ID3D11Resource *>(v[9].resource);
        snapshot(ctx,3,v[8]);
        snapshot(ctx,4,v[9]);
        depthTerms=it->second.depthTerms;
        resolve=v[7].generation;
        jx=a.jitter.x;jy=a.jitter.y;invalid=false;
    }
    struct Receipt { ComPtr<ID3D11Buffer> data; uint64_t epoch{}; bool resumed{}; };
    Receipt receipts[16];
    // Preserve submission order even when the staging ring wraps or skips epochs.
    unsigned pendingSlots[16]{}, pendingHead{}, pendingCount{};
    Feedback feedback;
    unsigned recoveredSDR{},recoveredTAA{},crossed{},reason{};
    unsigned skipped{};
    void tick(ID3D11DeviceContext *ctx,uint64_t epoch,bool order){
        if(stopped || failed)return;
        bool want=armed;
        if(epoch%8==0)want=GetFileAttributesA("C:/MetalScalerTiles/play-on")!=INVALID_FILE_ATTRIBUTES;
        if(!feature && !want)return;
        if(!feature){
            setup(ctx);
            start(ctx);
            D3D11_BUFFER_DESC b{};b.ByteWidth=68;b.Usage=D3D11_USAGE_STAGING;b.CPUAccessFlags=D3D11_CPU_ACCESS_READ;
            for(auto &r:receipts)check(device->CreateBuffer(&b,nullptr,&r.data),"receipt");
            invalidateTicket(ctx);
        }
        if(ctx!=captureOwner.Get())throw std::runtime_error("owner changed");
        while(pendingCount){
            auto &r=receipts[pendingSlots[pendingHead]];
            if(epoch<r.epoch+2)break;
            D3D11_MAPPED_SUBRESOURCE mapped{};
            auto hr=ctx->Map(r.data.Get(),0,D3D11_MAP_READ,D3D11_MAP_FLAG_DO_NOT_WAIT,&mapped);
            if(hr==DXGI_ERROR_WAS_STILL_DRAWING)break;
            check(hr,"receipt read");
            auto a=static_cast<UINT*>(mapped.pData);
            bool ok=feedback.confirmCamera(r.epoch,a[2],a[0],a[1],r.resumed);
            if(!ok || r.resumed || r.epoch%120==0) {
                float data[14];
                std::memcpy(data,a+3,sizeof(data));
                char report[320];
                std::snprintf(report,sizeof(report),"camera epoch=%llu flags=%u groups=%u stamp=%u eye=%.4f,%.4f,%.4f lens=%.6f,%.6f",
                    r.epoch,a[0],a[1],a[2],data[3],data[7],data[11],data[12],data[13]);
                ctx->Unmap(r.data.Get(),0);
                log(report);
            } else ctx->Unmap(r.data.Get(),0);

            if(!ok || r.resumed){
                char msg[160];std::snprintf(msg,sizeof(msg),"result epoch=%llu confirmed=%d seen=%llu",r.epoch,ok,epoch);log(msg);
            }
            r.epoch=0;
            pendingHead=(pendingHead+1)%16;
            --pendingCount;
            if(feedback.exhausted())throw std::runtime_error(
                feedback.hardFailures>12 ? "persistent producer rejection" : "persistent camera rejection");
        }
        if(armed && (!order || observed!=epoch)){
            transition.breakStream();
            if(previousRoute!=8){
                char msg[160];std::snprintf(msg,sizeof(msg),"native gap epoch=%llu order=%d taa=%d sdr=%d valid=%d",epoch,order,recorded==epoch,sceneEpoch==epoch,!invalid);log(msg);
            }
            previousRoute=8;
        }
        if(armed && (!order || attempted!=epoch || !evaluated)){
            feedback.breakStream();
            ++skipped;
        }
        if(!want){feedback.breakStream();transition.breakStream();}
        if(!armed && want)activation=epoch;
        if(want!=armed || (armed && epoch%120==0) || (!armed && feedback.submitted && epoch%240==0)){
            char msg[280];
            std::snprintf(msg,sizeof(msg),"scene active=%d epoch=%llu produced=%u accepted=%u rejected=%u skipped=%u resets=%u lockS=%u lockT=%u crossed=%u hard=%u transitionRun=%u",
                want,epoch,feedback.submitted,feedback.accepted,feedback.rejected,skipped,feedback.resets,recoveredSDR,recoveredTAA,crossed,feedback.hardFailures,feedback.transitionRun);
            log(msg);
        }
        if(feedback.submitted>=4800 || (armed && epoch-activation>=6000))throw std::runtime_error("bounded scene stop");
        if(armed && !want)invalidateTicket(ctx);
        armed=want;
    }
    void normalize(ID3D11DeviceContext *ctx){
        ID3D11ShaderResourceView *src[6]{};
        for (unsigned i=0;i<6;++i) src[i]=source[i].Get();
        ID3D11UnorderedAccessView *dst[]={color.uav.Get(),depth.uav.Get(),motion.uav.Get()};
        deferred->CSSetShader(shader.Get(),nullptr,0);
        deferred->CSSetShaderResources(0,6,src);
        deferred->CSSetUnorderedAccessViews(0,3,dst,nullptr);
        deferred->Dispatch((inputWidth+15)/16,(inputHeight+7)/8,1);
        ComPtr<ID3D11CommandList> list;
        check(deferred->FinishCommandList(FALSE,&list),"normalize finish");
        ctx->ExecuteCommandList(list.Get(),TRUE);

    }
    #include "live-gate.inc"
};

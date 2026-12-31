// Game-free D3D11 test. Build with the patched hook's proof.inc and the
// consumerShader extracted unchanged from odyssey_shadow.inc. Each invocation
// needs a fresh test prefix with an empty C:/MetalScalerTiles directory.
#include <windows.h>
#include <vector>
#include <dxgi.h>
#include <d3d11_1.h>
#include <wrl/client.h>
#include <cstdio>
using Microsoft::WRL::ComPtr;
#define OK(call) do{HRESULT hr=(call);if(FAILED(hr)){printf("failed line %d %08lx\n",__LINE__,(unsigned long)hr);return 1;}}while(0)
#include <d3dcompiler.h>
#include <cstdint>
#include <stdexcept>
#include <cstring>
static void log(const char *s){static FILE *f=fopen("C:/consumer.log","wb");fprintf(f,"%s\n",s);fflush(f);}
void check(HRESULT hr,const char* s){if(FAILED(hr))throw std::runtime_error(s);}
#include "shader.inc"
#include "proof.inc"
int main(int argc, char **argv) try {
    const char *mode=argc==2?argv[1]:"default";
    auto is=[&](const char *name){return strcmp(mode,name)==0;};
    if(argc>2 || !(is("default") || is("mask") || is("reject") || is("stale") || is("miss") || is("uav")))return 7;
    HWND w=CreateWindowW(L"STATIC",L"Boundary control",WS_OVERLAPPEDWINDOW,10,10,480,270,nullptr,nullptr,GetModuleHandleW(nullptr),nullptr);
    if(!w)return 2;
    ShowWindow(w,SW_SHOWNOACTIVATE);
    DXGI_SWAP_CHAIN_DESC sc{};
    sc.BufferDesc.Width=1920;sc.BufferDesc.Height=1080;sc.BufferDesc.Format=DXGI_FORMAT_R8G8B8A8_UNORM;
    sc.SampleDesc.Count=1;sc.BufferUsage=DXGI_USAGE_RENDER_TARGET_OUTPUT;
    sc.BufferCount=3;sc.OutputWindow=w;sc.Windowed=TRUE;sc.SwapEffect=DXGI_SWAP_EFFECT_FLIP_DISCARD;
    ComPtr<IDXGISwapChain> swap;
    ComPtr<ID3D11Device> d;ComPtr<ID3D11DeviceContext> ctx;
    OK(D3D11CreateDeviceAndSwapChain(nullptr,D3D_DRIVER_TYPE_HARDWARE,nullptr,0,nullptr,0,D3D11_SDK_VERSION,&sc,&swap,&d,nullptr,&ctx));
    ComPtr<ID3D11Texture2D> b,t;
    OK(swap->GetBuffer(0,IID_ID3D11Texture2D,(void**)b.GetAddressOf()));
    D3D11_TEXTURE2D_DESC desc{};b->GetDesc(&desc);
    desc.BindFlags=D3D11_BIND_RENDER_TARGET|D3D11_BIND_SHADER_RESOURCE;desc.MiscFlags=0;
    OK(d->CreateTexture2D(&desc,nullptr,&t));
    ComPtr<ID3D11RenderTargetView> view;
    OK(d->CreateRenderTargetView(b.Get(),nullptr,&view));


    Proof proof;
    proof.setup(d.Get());
    ComPtr<ID3DBlob> code,errors;
    OK(D3DCompile(consumerShader,sizeof(consumerShader)-1,nullptr,nullptr,nullptr,"composite","ps_5_0",0,0,&code,&errors));
    ComPtr<ID3D11PixelShader> ps;
    OK(d->CreatePixelShader(code->GetBufferPointer(),code->GetBufferSize(),nullptr,&ps));
    code.Reset();
    const char vs[]=R"(float4 main(uint n:SV_VertexID,out float2 uv:TEXCOORD0):SV_Position {
      uv=float2(n&1,n>>1);return float4(uv*float2(2,-2)+float2(-1,1),0,1);})";
    OK(D3DCompile(vs,sizeof(vs)-1,nullptr,nullptr,nullptr,"main","vs_5_0",0,0,&code,&errors));
    ComPtr<ID3D11VertexShader> vertex;
    OK(d->CreateVertexShader(code->GetBufferPointer(),code->GetBufferSize(),nullptr,&vertex));
    D3D11_BUFFER_DESC bd{};bd.ByteWidth=68;bd.BindFlags=D3D11_BIND_SHADER_RESOURCE;
    bd.MiscFlags=D3D11_RESOURCE_MISC_BUFFER_STRUCTURED;bd.StructureByteStride=4;
    ComPtr<ID3D11Buffer> flag,constant;
    OK(d->CreateBuffer(&bd,nullptr,&flag));
    ComPtr<ID3D11ShaderResourceView> status;
    OK(d->CreateShaderResourceView(flag.Get(),nullptr,&status));
    bd={};bd.ByteWidth=16;bd.BindFlags=D3D11_BIND_CONSTANT_BUFFER;

    ComPtr<ID3D11DeviceContext> record;
    OK(d->CreateDeferredContext(0,&record));
    D3D11_VIEWPORT vp{0,0,1920,1080,0,1};
    // Three vertical HUD strips: clear, premultiplied and opaque. The scene
    // and FX textures are distinct constants, so no temporal producer is needed.
    std::vector<UINT> hud(1920*1080);
    for(size_t k=0;k<hud.size();++k)hud[k]=k%1920<640?0:k%1920<1280?0x80000040:0xff604020;
    ctx->UpdateSubresource(t.Get(),0,nullptr,hud.data(),7680,0);
    ComPtr<ID3D11Texture2D> scene,fx;
    OK(d->CreateTexture2D(&desc,nullptr,&fx));
    desc.Width=1344;desc.Height=756;
    OK(d->CreateTexture2D(&desc,nullptr,&scene));
    std::vector<UINT> color(1920*1080,0xff204080);
    ctx->UpdateSubresource(scene.Get(),0,nullptr,color.data(),1344*4,0);
    std::fill(color.begin(),color.end(),0xff00ff00);
    ctx->UpdateSubresource(fx.Get(),0,nullptr,color.data(),7680,0);
    ComPtr<ID3D11ShaderResourceView> ui,native,output;
    OK(d->CreateShaderResourceView(t.Get(),nullptr,&ui));
    OK(d->CreateShaderResourceView(scene.Get(),nullptr,&native));
    OK(d->CreateShaderResourceView(fx.Get(),nullptr,&output));
    D3D11_SAMPLER_DESC samp{};
    samp.Filter=D3D11_FILTER_MIN_MAG_MIP_LINEAR;
    samp.AddressU=samp.AddressV=samp.AddressW=D3D11_TEXTURE_ADDRESS_CLAMP;
    samp.ComparisonFunc=D3D11_COMPARISON_NEVER;
    samp.MaxAnisotropy=1;
    ComPtr<ID3D11SamplerState> sampler;
    OK(d->CreateSamplerState(&samp,&sampler));
    ComPtr<ID3D11Buffer> brightness;
    float values[]={1,0,0,0};
    D3D11_SUBRESOURCE_DATA data{values,0,0};
    OK(d->CreateBuffer(&bd,&data,&brightness));
    if(is("miss"))vp.Width=640;
    const float zero[4]={};
    ctx->ClearRenderTargetView(proof.tagRT.Get(),zero);
    proof.pixels=true;
    for(unsigned i=7553;i<7565;i++){
        unsigned phase=(i-7553)%3;
        UINT words[17]={phase==2?4u:0u,16200,i};
        if(!phase)memset(words,0,sizeof(words));
        if(is("stale"))words[2]=i-1;
        ctx->UpdateSubresource(flag.Get(),0,nullptr,words,0,0);
        UINT epoch[4]={i};
        D3D11_SUBRESOURCE_DATA init{epoch,0,0};
        bd.Usage=D3D11_USAGE_IMMUTABLE;
        OK(d->CreateBuffer(&bd,&init,&constant));
        auto *r=record.Get();
        r->RSSetViewports(1,&vp);
        r->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLESTRIP);
        r->VSSetShader(vertex.Get(),nullptr,0);
        r->PSSetShader(ps.Get(),nullptr,0);
        ID3D11ShaderResourceView *views[]={ui.Get(),native.Get(),output.Get(),status.Get()};
        r->PSSetSamplers(2,1,sampler.GetAddressOf());
        r->PSSetConstantBuffers(6,1,brightness.GetAddressOf());
        r->PSSetShaderResources(85,4,views);
        r->PSSetConstantBuffers(13,1,constant.GetAddressOf());
        r->OMSetRenderTargets(1,view.GetAddressOf(),nullptr);
        D3D11_BLEND_DESC blend{};
        blend.IndependentBlendEnable=TRUE;
        for(auto &target:blend.RenderTarget){
            target={FALSE,D3D11_BLEND_ONE,D3D11_BLEND_ZERO,D3D11_BLEND_OP_ADD,
                    D3D11_BLEND_ONE,D3D11_BLEND_ZERO,D3D11_BLEND_OP_ADD,15};
        }
        blend.RenderTarget[1].RenderTargetWriteMask=0;
        if(is("reject"))blend.RenderTarget[0].RenderTargetWriteMask=7;
        ComPtr<ID3D11BlendState> mask;
        OK(d->CreateBlendState(&blend,&mask));
        const FLOAT factors[]={0.25f,0.5f,0.75f,1};
        const UINT samples=0xabcd1235;
        auto *inherited=!is("default")?mask.Get():nullptr;
        r->OMSetBlendState(inherited,factors,samples);

#ifndef BASELINE
        if(is("uav")){
            D3D11_BUFFER_DESC storage{};
            storage.ByteWidth=16;
            storage.BindFlags=D3D11_BIND_UNORDERED_ACCESS;
            storage.MiscFlags=D3D11_RESOURCE_MISC_BUFFER_STRUCTURED;
            storage.StructureByteStride=4;
            ComPtr<ID3D11Buffer> buffer;
            ComPtr<ID3D11UnorderedAccessView> uav,queried;
            OK(d->CreateBuffer(&storage,nullptr,&buffer));
            OK(d->CreateUnorderedAccessView(buffer.Get(),nullptr,&uav));
            r->OMSetRenderTargetsAndUnorderedAccessViews(1,view.GetAddressOf(),nullptr,1,1,uav.GetAddressOf(),nullptr);
            bool accepted=proof.prepare(r,i);
            r->OMGetRenderTargetsAndUnorderedAccessViews(0,nullptr,nullptr,1,1,&queried);
            if(queried.Get()!=uav.Get())return 8;
            return accepted?9:4;
        }
        if(!proof.prepare(r,i))return 4;
#endif
        // Force native via an unbound status SRV for the reference draw.
        ID3D11ShaderResourceView *empty=nullptr;
        r->PSSetShaderResources(88,1,&empty);
        r->OMSetRenderTargets(1,proof.nativeRT.GetAddressOf(),nullptr);
        r->Draw(4,0);
        r->PSSetShaderResources(88,1,status.GetAddressOf());
        proof.begin(r,view.Get(),i);
        r->Draw(4,0);
        proof.end(r,view.Get(),flag.Get(),b.Get(),t.Get(),i);
        ComPtr<ID3D11BlendState> restored;
        FLOAT readback[4];
        UINT bits;
        r->OMGetBlendState(&restored,readback,&bits);
        if(restored.Get()!=inherited || bits!=samples || memcmp(factors,readback,sizeof(factors)))return 5;
        ComPtr<ID3D11RenderTargetView> first,second;
        ID3D11RenderTargetView *targets[2]{};
        r->OMGetRenderTargets(2,targets,nullptr);
        first.Attach(targets[0]);
        second.Attach(targets[1]);
        if(first.Get()!=view.Get() || second)return 6;
        ComPtr<ID3D11CommandList> list;
        OK(r->FinishCommandList(FALSE,&list));
        ctx->ExecuteCommandList(list.Get(),TRUE);
        proof.submit(ctx.Get(),swap.Get(),b.Get(),i,true);
        OK(swap->Present(1,0));
        Sleep(35);
    }
    ctx->Flush();Sleep(500);proof.drain(ctx.Get());
    return proof.pending?2:0;
} catch(const std::exception &e) {
    log(e.what());
    return 3;
}

// The swapchain and context are native. Texture::GetDevice may be intercepted.
// Compare with a resource created on this context's device via the same API.
bool identical(IUnknown *a,IUnknown *b) {
    ComPtr<IUnknown> x,y;
    return a && b && SUCCEEDED(a->QueryInterface(IID_IUnknown,(void**)x.GetAddressOf())) &&
        SUCCEEDED(b->QueryInterface(IID_IUnknown,(void**)y.GetAddressOf())) && x && x.Get()==y.Get();
}
void refreshStream(IDXGISwapChain *swap,ID3D11DeviceContext *ctx) {
    shadow.expectedRT=0;
    if(!swap || (shadow.stream && shadow.stream!=swap) || ctx!=shadow.captureOwner.Get())return;
    ComPtr<ID3D11Texture2D> back;
    ComPtr<ID3D11Device> chain,returned,reference;
    if(FAILED(swap->GetBuffer(0,IID_ID3D11Texture2D,(void**)back.GetAddressOf())) ||
       FAILED(swap->GetDevice(IID_ID3D11Device,(void**)chain.GetAddressOf())) || !back)return;
    D3D11_TEXTURE2D_DESC d{};back->GetDesc(&d);
    back->GetDevice(&returned);shadow.fx.tex->GetDevice(&reference);
    if(!identical(returned.Get(),reference.Get()) || !identical(chain.Get(),shadow.device.Get()) ||
       d.Width!=1920 || d.Height!=1080 || d.Format!=DXGI_FORMAT_R8G8B8A8_UNORM ||
       d.SampleDesc.Count!=1 || d.ArraySize!=1 || d.MipLevels!=1 || d.BindFlags!=D3D11_BIND_RENDER_TARGET)return;
    constexpr GUID key={0x72299288,0x2c68,0x4ad8,{0x94,0x5d,0x2b,0xfb,0x5a,0xa9,0xc6,0x09}};
    auto token=[&](ID3D11Device *d){
        uintptr_t tag{}; UINT size=sizeof(tag);
        return d && d->GetPrivateData(key,&size,&tag)==S_OK && size==sizeof(tag)?tag:uintptr_t{};
    };
    if(!token(returned.Get()) || token(returned.Get())!=token(chain.Get()))return;
    shadow.stream=swap;
    shadow.expectedRT=uintptr_t(static_cast<ID3D11Resource*>(back.Get()));
}

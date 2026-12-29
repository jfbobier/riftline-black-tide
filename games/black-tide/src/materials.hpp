// SPDX-License-Identifier: MIT
#pragma once
#include "focus.hpp"
#include <objidl.h>
#include <gdiplus.h>
#pragma comment(lib,"gdiplus.lib")
struct BitmapLibrary {
    ULONG_PTR token{};
    BitmapLibrary(){
        Gdiplus::GdiplusStartupInput init;
        if(Gdiplus::GdiplusStartup(&token,&init,nullptr)!=Gdiplus::Ok)
            throw std::runtime_error("Could not start GDI+");
    }
    ~BitmapLibrary(){Gdiplus::GdiplusShutdown(token);}
};
struct Materials {
    ComPtr<gpu::ShaderResourceView> maps[3];
    inline static constexpr const char *scans[]={"metal_plate_02","concrete_wall_008","brushed_concrete"};
    inline static constexpr const char *suffix[]={"_diff_2k.jpg","_nor_dx_2k.jpg","_arm_1k.jpg"};
    static vector<fs::path> files(){
        vector<fs::path> result;
        for(auto* scan:scans)for(auto* part:suffix)result.push_back(root/"assets"/(string(scan)+part));
        return result;
    }
    void load(gpu::Device*d,gpu::DeviceContext*c){
        BitmapLibrary images;
        vector<uint8_t> normals[3];
        for(int k=0;k<3;k++){
            UINT n=k==2?1024:2048;
            D3D11_TEXTURE2D_DESC desc{};
            desc.Width=desc.Height=n;desc.ArraySize=3;desc.SampleDesc.Count=1;
            desc.MipLevels=k==2?11:12;desc.Format=DXGI_FORMAT_B8G8R8A8_UNORM;
            desc.BindFlags=D3D11_BIND_RENDER_TARGET|D3D11_BIND_SHADER_RESOURCE;
            if(k!=2)desc.MiscFlags=D3D11_RESOURCE_MISC_GENERATE_MIPS;
            ComPtr<gpu::Texture2D> texture;
            HR(d->CreateTexture2D(&desc,nullptr,&texture));
            for(UINT i=0;i<3;i++){
                fs::path file=root/"assets"/(string(scans[i])+suffix[k]);
                Gdiplus::Bitmap bitmap(file.c_str(),FALSE);
                if(bitmap.GetWidth()!=n||bitmap.GetHeight()!=n)throw std::runtime_error("Check image "+file.string());
                Gdiplus::BitmapData pixels{};
                Gdiplus::Rect rectangle(0,0,n,n);
                if(bitmap.LockBits(&rectangle,Gdiplus::ImageLockModeRead,PixelFormat32bppARGB,&pixels)!=Gdiplus::Ok)
                    throw std::runtime_error("Could not decode "+file.filename().string());
                auto bytes=static_cast<const uint8_t*>(pixels.Scan0);
                if(k==1){
                    normals[i].resize(n*n*4);
                    for(UINT row=0;row<n;row++)memcpy(normals[i].data()+row*n*4,bytes+int(row)*pixels.Stride,n*4);
                }
                if(k==2){
                    rift::materialMips(n,bytes,pixels.Stride,normals[i].data(),n*8,
                        [&](UINT level,UINT side,const uint8_t* data){
                            c->UpdateSubresource(texture.Get(),D3D11CalcSubresource(level,i,desc.MipLevels),
                                                 nullptr,data,side*4,0);
                        });
                }else c->UpdateSubresource(texture.Get(),D3D11CalcSubresource(0,i,desc.MipLevels),nullptr,pixels.Scan0,pixels.Stride,0);
                bitmap.UnlockBits(&pixels);
            }
            HR(d->CreateShaderResourceView(texture.Get(),nullptr,&maps[k]));
            if(k!=2)c->GenerateMips(maps[k].Get());
        }
    }
};

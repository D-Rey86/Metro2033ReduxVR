#pragma once
#include "NativeBackpackObjective.h"
#include "DDSTextureLoader.h"
#include <d3d11_1.h>
#include <wrl/client.h>
#include <array>
#include <cstdio>
#include <cwchar>
#include <vector>

namespace NativeVisualReplay {
// The original paper is a reserved 512 texel tile in the journal's sole
// albedo. Repaint that tile only when the displayed tasks or reserve counts change.
class BackpackJournalInk {
    static constexpr unsigned Size=512, Levels=10;
    Microsoft::WRL::ComPtr<ID3D11Texture2D> texture_;
    Microsoft::WRL::ComPtr<ID3D11ShaderResourceView> view_;
    std::vector<BYTE> paper_;
    std::array<std::vector<BYTE>,Levels> pixels_;
    HDC dc_=nullptr;
    HBITMAP bitmap_=nullptr;
    HGDIOBJ previous_=nullptr;
    BYTE* ink_=nullptr;
    NativeBackpackObjective::Page last_{};
    unsigned generation_=~0u;
    ULONGLONG nextRead_=0;
    bool requestedAmmo_=false;

    static bool Equal(const NativeBackpackObjective::Page& a,const NativeBackpackObjective::Page& b){
        if(a.present!=b.present || a.ammoPage!=b.ammoPage || a.count!=b.count || !(a.ammo==b.ammo))return false;
        for(unsigned i=0;i<a.count;++i)
            if(a.rows[i].heading!=b.rows[i].heading || std::wcscmp(a.rows[i].text,b.rows[i].text))return false;
        return true;
    }

    // Segoe Print has generous built-in line spacing. Measure each word
    // against the paper and use the same line breaks for drawing. Long
    // lists keep sentence case for the body and caps for task headings.
    int Layout(const NativeBackpackObjective::Page& page,int height,bool render){
        const HFONT body=CreateFontW(-height,height<=16?(height*5)/11:0,0,0,FW_NORMAL,FALSE,FALSE,FALSE,DEFAULT_CHARSET,
            OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,ANTIALIASED_QUALITY,DEFAULT_PITCH,L"Segoe Print");
        const HFONT heading=CreateFontW(-(height+3),0,0,0,FW_BOLD,FALSE,FALSE,FALSE,DEFAULT_CHARSET,
            OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,ANTIALIASED_QUALITY,DEFAULT_PITCH,L"Segoe Print");
        if(!body||!heading){
            if(body)DeleteObject(body);
            if(heading)DeleteObject(heading);
            return Size;
        }
        const auto original=GetCurrentObject(dc_,OBJ_FONT);
        int top=98;
        for(unsigned i=0;i<page.count;++i){
            const auto& row=page.rows[i];
            SelectObject(dc_,row.heading?heading:body);
            wchar_t text[NativeBackpackObjective::MaxCharacters];
            int length=int(std::wcslen(row.text));
            std::memcpy(text,row.text,(length+1)*sizeof(wchar_t));
            if(row.heading||height>16)CharUpperBuffW(text,DWORD(length));
            if(row.heading&&i)top+=height<=16?2:4;
            const int spacing=height<=16?3:height/4+2;
            const int step=height+spacing+(row.heading?7:4);
            for(int start=0;start<length;){
                int count=0;
                SIZE extent{};
                GetTextExtentExPointW(dc_,text+start,length-start,322,&count,nullptr,&extent);
                if(!count)count=1;
                if(start+count<length){
                    int split=count;
                    while(split&&text[start+split]!=L' ')--split;
                    if(split)count=split;
                }
                if(render)TextOutW(dc_,80,top-height/5,text+start,count);
                start+=count;
                while(start<length&&text[start]==L' ')++start;
                top+=step;
            }
        }
        SelectObject(dc_,original);
        DeleteObject(body);
        DeleteObject(heading);
        return top;
    }

    static constexpr int Footer=378;
    void Symbol(BackpackAmmo::Icon icon,int x,int y){
        using namespace BackpackAmmo;
        POINT old{};
        if(!SetViewportOrgEx(dc_,x,y,&old))return;
        switch(icon){
        case Rifle:{
            POINT pts[]={{8,0},{11,7},{11,10},{13,12},{13,23},{3,23},{3,12},{5,10},{5,7}};
            Polygon(dc_,pts,8);
            break;
        }
        case Short:
            RoundRect(dc_,3,5,14,22,9,9);
            Rectangle(dc_,2,11,15,23);
            break;
        case Shell:
            Rectangle(dc_,2,2,15,19);
            Rectangle(dc_,1,20,16,24);
            break;
        case Arrow:{
            POINT pts[]={{8,0},{15,9},{10,7},{10,16},{14,20},{14,24},{8,21},
                {2,24},{2,20},{6,16},{6,7},{1,9}};
            Polygon(dc_,pts,12);
            break;
        }
        case Pellets:
            Ellipse(dc_,4,2,13,11);Ellipse(dc_,0,12,8,20);Ellipse(dc_,9,12,17,20);
            break;
        case Star:{
            POINT pts[]={{8,0},{11,8},{19,8},{13,13},{16,21},{8,16},{0,21},{3,13},{-3,8},{5,8}};
            Polygon(dc_,pts,10);
            break;
        }
        case Flame:{
            POINT pts[]={{6,0},{13,8},{14,13},{17,10},{16,19},{10,24},{4,22},{0,17},{1,9},{4,13},{7,7}};
            Polygon(dc_,pts,10);
            break;
        }
        }
        SetViewportOrgEx(dc_,old.x,old.y,nullptr);
    }

    void Field(const wchar_t* text,RECT rect,UINT align){
        SIZE size{};
        const int length=int(std::wcslen(text)),width=rect.right-rect.left;
        GetTextExtentPoint32W(dc_,text,length,&size);
        HFONT fittedFont=nullptr;
        HGDIOBJ original=nullptr;
        if(size.cx>width){
            LOGFONTW spec{};
            GetObjectW(GetCurrentObject(dc_,OBJ_FONT),sizeof(spec),&spec);
            spec.lfHeight=-MulDiv(22,width,size.cx);
            fittedFont=CreateFontIndirectW(&spec);
            if(fittedFont)original=SelectObject(dc_,fittedFont);
        }
        DrawTextW(dc_,text,length,&rect,align|DT_VCENTER|DT_SINGLELINE|DT_NOPREFIX);
        if(fittedFont){SelectObject(dc_,original);DeleteObject(fittedFont);}
    }

    void JournalPage(const NativeBackpackObjective::Page& page){
        const auto font=CreateFontW(-23,0,0,0,FW_BOLD,FALSE,FALSE,FALSE,DEFAULT_CHARSET,
            OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,ANTIALIASED_QUALITY,DEFAULT_PITCH,L"Segoe Print");
        if(!font)return;
        const auto original=SelectObject(dc_,font);
        const auto brush=SelectObject(dc_,GetStockObject(BLACK_BRUSH));
        const auto pen=SelectObject(dc_,GetStockObject(BLACK_PEN));
        if(page.ammoPage){
            Ledger(page.ammo);
        }else if(page.count){
            int size=24;
            while(size>12&&Layout(page,size,false)>Footer-3)--size;
            const int saved=SaveDC(dc_);
            IntersectClipRect(dc_,74,94,407,Footer);
            Layout(page,size,true);
            RestoreDC(dc_,saved);
        }else{
            Field(L"No current tasks",{80,190,402,254},DT_CENTER);
        }
        MoveToEx(dc_,80,Footer,nullptr);LineTo(dc_,402,Footer+1);
        const auto prior=SetTextColor(dc_,RGB(132,18,10));
        Field(page.ammoPage?L"2 / 2":L"1 / 2",{80,Footer+1,154,416},DT_LEFT);
        Field(L"Press Trigger To Switch",{152,Footer+1,402,416},DT_RIGHT);
        SetTextColor(dc_,prior);
        SelectObject(dc_,pen);SelectObject(dc_,brush);SelectObject(dc_,original);
        DeleteObject(font);
    }

    void Ledger(const BackpackAmmo::Reserves& ammo){
        Field(L"AMMO RESERVES",{80,100,402,139},DT_CENTER);
        MoveToEx(dc_,80,141,nullptr);LineTo(dc_,402,140);
        if(!ammo.visible){
            Field(L"No reserves",{80,190,402,254},DT_CENTER);
            return;
        }
        // One wide column for normal campaign inventories. Keep all
        // qualified pools on page two even with rare types in the bank.
        unsigned entries=0;
        for(unsigned i=0;i<BackpackAmmo::total;++i)if(ammo.Shows(i))++entries;
        const bool compact=entries>6;
        const int step=entries>12?32:(entries>4?37:47);
        const int width=compact?151:322;
        const int rows=compact?int(ammo.Lines()):int(entries);
        const int top=149+(220-rows*step)/2;
        unsigned n=0;
        for(unsigned i=0;i<BackpackAmmo::total;++i){
            if(!ammo.Shows(i))continue;
            const int x=80+(compact?int(n%2)*171:0),y=top+int(compact?n/2:n)*step;
            ++n;
            const auto& pool=BackpackAmmo::pools[i];
            Symbol(pool.icon,x+3,y+(step-23)/2);
            wchar_t value[12];
            const int length=swprintf_s(value,L"%u",ammo.rounds[i]);
            SIZE extent{};
            GetTextExtentPoint32W(dc_,value,length,&extent);
            const int split=x+width-(extent.cx>width/2?width/2:extent.cx);
            const auto label=compact?pool.label:pool.name;
            Field(label,{x+(compact?26:35),y,split-4,y+step},DT_LEFT);
            Field(value,{split,y,x+width,y+step},DT_RIGHT);
            if(!compact){
                GetTextExtentPoint32W(dc_,label,int(std::wcslen(label)),&extent);
                for(int dot=x+int(extent.cx)+49;dot<split-10;dot+=11)
                    Ellipse(dc_,dot,y+step/2+6,dot+2,y+step/2+8);
            }
            if(i==ammo.active){
                const auto red=CreatePen(PS_SOLID,3,RGB(164,12,6));
                if(red){
                    const auto prev=SelectObject(dc_,red);
                    const int line=y+step/2+(compact?15:17);
                    MoveToEx(dc_,x+2,line+1,nullptr);LineTo(dc_,x+width/2,line-1);LineTo(dc_,x+width-2,line);
                    SelectObject(dc_,prev);DeleteObject(red);
                }
            }
        }
    }

    void Paint(ID3D11DeviceContext1* context,const NativeBackpackObjective::Page& page){
        if(!view_)return;
        auto& top=pixels_[0];
        std::memcpy(top.data(),paper_.data(),paper_.size());
        if(page.present){
            std::memset(ink_,255,Size*Size*4);
            JournalPage(page);
            GdiFlush();
            for(size_t i=0;i<top.size();i+=4){
                // GDI writes BGR, the journal tile is RGBA.
                for(unsigned c=0;c<3;++c){
                    const unsigned shade=48+207*unsigned(ink_[i+2-c])/255;
                    top[i+c]=BYTE((unsigned(top[i+c])*shade+127)/255);
                }
            }
        }
        for(unsigned level=0;level<Levels;++level){
            const unsigned size=Size>>level;
            auto& dest=pixels_[level];
            if(level){
                const auto& source=pixels_[level-1];
                for(unsigned y=0;y<size;++y)for(unsigned x=0;x<size;++x)for(unsigned c=0;c<4;++c){
                    const unsigned from=(y*size*4+x*2)*4+c;
                    dest[(y*size+x)*4+c]=BYTE((unsigned(source[from])+source[from+4]
                        +source[from+size*8]+source[from+size*8+4]+2)/4);
                }
            }
            const D3D11_BOX tile={0,0,0,size,size,1};
            context->UpdateSubresource(texture_.Get(),level,&tile,dest.data(),size*4,0);
        }
    }
public:
    ~BackpackJournalInk(){
        if(previous_)SelectObject(dc_,previous_);
        if(bitmap_)DeleteObject(bitmap_);
        if(dc_)DeleteDC(dc_);
    }
    HRESULT Load(ID3D11Device1* device,const wchar_t* root)try{
        if(!device||!root)return E_INVALIDARG;
        wchar_t path[MAX_PATH];
        if(swprintf_s(path,L"%s\\paper.rgba",root)<0)return E_INVALIDARG;
        FILE* file=nullptr;
        if(_wfopen_s(&file,path,L"rb")||!file)return E_INVALIDARG;
        paper_.resize(Size*Size*4);
        const bool read=fread(paper_.data(),1,paper_.size(),file)==paper_.size()&&fgetc(file)==EOF;
        fclose(file);
        if(!read)return E_INVALIDARG;
        if(swprintf_s(path,L"%s\\albedo.dds",root)<0)return E_INVALIDARG;
        Microsoft::WRL::ComPtr<ID3D11Resource> resource;
        auto result=DirectX::CreateDDSTextureFromFileEx(device,path,0,D3D11_USAGE_DEFAULT,D3D11_BIND_SHADER_RESOURCE,
            0,0,DirectX::DDS_LOADER_DEFAULT,resource.GetAddressOf(),view_.GetAddressOf(),nullptr);
        if(FAILED(result))return result;
        if(FAILED(resource.As(&texture_)))return E_INVALIDARG;
        D3D11_TEXTURE2D_DESC desc;
        texture_->GetDesc(&desc);
        if(desc.Width!=2048||desc.Height!=2048||desc.MipLevels<Levels||desc.Format!=DXGI_FORMAT_R8G8B8A8_UNORM)
            return E_INVALIDARG;
        BITMAPINFO info{};
        info.bmiHeader.biSize=sizeof(info.bmiHeader);
        info.bmiHeader.biWidth=Size;
        info.bmiHeader.biHeight=-int(Size);
        info.bmiHeader.biPlanes=1;
        info.bmiHeader.biBitCount=32;
        dc_=CreateCompatibleDC(nullptr);
        void* bits=nullptr;
        if(!dc_)return E_FAIL;
        bitmap_=CreateDIBSection(dc_,&info,DIB_RGB_COLORS,&bits,nullptr,0);
        if(!bitmap_||!bits)return E_FAIL;
        ink_=static_cast<BYTE*>(bits);
        previous_=SelectObject(dc_,bitmap_);
        SetTextColor(dc_,RGB(0,0,0));
        SetBkMode(dc_,TRANSPARENT);
        for(unsigned level=0;level<Levels;++level){
            const auto size=Size>>level;
            pixels_[level].resize(size*size*4);
        }
        return S_OK;
    }catch(const std::bad_alloc&){return E_OUTOFMEMORY;}

    ID3D11ShaderResourceView* View()const{return view_.Get();}
    void Update(ID3D11DeviceContext1* context,unsigned generation,bool held,bool ammoPage){
        if(!view_||!ink_)return;
        if(generation_!=generation){
            const NativeBackpackObjective::Page blank{};
            if(last_.present)Paint(context,blank);
            last_=blank;
            generation_=generation;
            nextRead_=0;
        }
        if(!held){
            nextRead_=0;
            return;
        }
        const auto now=GetTickCount64();
        if(now<nextRead_&&requestedAmmo_==ammoPage)return;
        requestedAmmo_=ammoPage;
        nextRead_=now+125;
        NativeBackpackObjective::Page page{};
        if(!NativeBackpackObjective::Read(page,ammoPage)||Equal(page,last_))return;
        Paint(context,page);
        last_=page;
    }
};
}

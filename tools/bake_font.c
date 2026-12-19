/* tools/bake_font.c: render every glyph of data/font.ttf at 16 and 32 px with SDL_ttf, check that strings
   composed from single glyphs (plus the fi/fl ligatures) match SDL_ttf's own render, and write the raw font
   table. Run through tools/bake_font.sh, which also zlib-packs it into data/font.bin. */
#include <SDL.h>
#include <SDL_ttf.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
static int enc(unsigned c, char *o){ if(c<0x80){o[0]=c;o[1]=0;return 1;} if(c<0x800){o[0]=0xC0|c>>6;o[1]=0x80|(c&63);o[2]=0;return 2;}
 if(c<0x10000){o[0]=0xE0|c>>12;o[1]=0x80|((c>>6)&63);o[2]=0x80|(c&63);o[3]=0;return 3;}
 o[0]=0xF0|c>>18;o[1]=0x80|((c>>12)&63);o[2]=0x80|((c>>6)&63);o[3]=0x80|(c&63);o[4]=0;return 4;}
typedef struct { unsigned cp; int adv, w, h; unsigned char *a; } G;
static G gl[2][2000]; static int ng;
static unsigned cps[2000];
static unsigned char *alpha_of(SDL_Surface *s){ SDL_Surface *c=SDL_ConvertSurfaceFormat(s,SDL_PIXELFORMAT_ARGB8888,0);
 unsigned char *a=malloc(c->w*c->h); for(int y=0;y<c->h;y++)for(int x=0;x<c->w;x++) a[y*c->w+x]=((Uint32*)((Uint8*)c->pixels+y*c->pitch))[x]>>24; SDL_FreeSurface(c); return a; }
int main(int argc,char**argv){
 SDL_Init(0); TTF_Init();
 FILE *cl=fopen(argv[2],"r"); unsigned u; while(fscanf(cl,"%u",&u)==1) cps[ng++]=u; fclose(cl);
 FILE *o=fopen(argv[3],"wb"); fwrite("LFN1",1,4,o); int sizes[2]={16,32};
 for(int si=0;si<2;si++){ TTF_Font *f=TTF_OpenFont(argv[1],sizes[si]); TTF_SetFontHinting(f,TTF_HINTING_NONE);
  int H=TTF_FontHeight(f); int n=0;
  for(int i=0;i<ng;i++){ char s[8]; enc(cps[i],s); SDL_Color w={255,255,255,255};
   SDL_Surface *su=TTF_RenderUTF8_Blended(f,s,w); if(!su) continue; int adv=0,mx,Mx,my,My; TTF_GlyphMetrics32(f,cps[i],&mx,&Mx,&my,&My,&adv);
   G *g=&gl[si][n++]; g->cp=cps[i]; g->adv=adv; g->w=su->w; g->h=su->h; g->a=alpha_of(su); SDL_FreeSurface(su); }
  fwrite(&H,4,1,o); fwrite(&n,4,1,o);
  for(int i=0;i<n;i++){ G*g=&gl[si][i]; short h[4]={g->adv,g->w,g->h,0}; fwrite(&g->cp,4,1,o); fwrite(h,2,4,o); fwrite(g->a,1,g->w*g->h,o); }
  static int kp[200000][3]; int nk=0; int sw[2000];
  for(int i=0;i<n;i++){ char a[8]; enc(gl[si][i].cp,a); int ww,hh; TTF_SizeUTF8(f,a,&ww,&hh); sw[i]=ww; }
  for(int i=0;i<n;i++) for(int j=0;j<n;j++){ char a[16]; int l=enc(gl[si][i].cp,a); enc(gl[si][j].cp,a+l); int ww,hh; TTF_SizeUTF8(f,a,&ww,&hh);
    int k=ww-sw[i]-sw[j]; if(k) { kp[nk][0]=gl[si][i].cp; kp[nk][1]=gl[si][j].cp; kp[nk][2]=k; nk++; } }
  /* pairs whose width differs are ligatures (fi, fl): bake the pair as one glyph */
  int base=n; fwrite(&nk,4,1,o);
  for(int i=0;i<nk;i++){ char a[16]; int l=enc(kp[i][0],a); enc(kp[i][1],a+l); SDL_Color w={255,255,255,255};
    SDL_Surface *su=TTF_RenderUTF8_Blended(f,a,w); int ww,hh; TTF_SizeUTF8(f,a,&ww,&hh);
    G*g=&gl[si][base+i]; g->cp=0xF0000+i; g->adv=ww; g->w=su->w; g->h=su->h; g->a=alpha_of(su); SDL_FreeSurface(su);
    unsigned A=kp[i][0],B=kp[i][1]; short h[4]={g->adv,g->w,g->h,0};
    fwrite(&A,4,1,o); fwrite(&B,4,1,o); fwrite(h,2,4,o); fwrite(g->a,1,g->w*g->h,o);
    printf("size %d: ligature %c%c adv %d\n",sizes[si],A,B,ww); }
  /* verify: test strings from argv[4] (one per line) */
  FILE *t=fopen(argv[4],"r"); char line[600]; int bad=0,tot=0;
  while(fgets(line,sizeof line,t)){ line[strcspn(line,"\n")]=0; if(!*line) continue; tot++;
   SDL_Color w={255,255,255,255}; SDL_Surface *su=TTF_RenderUTF8_Blended(f,line,w); if(!su) continue;
   unsigned char *ref=alpha_of(su); int W=su->w,Hh=su->h; SDL_FreeSurface(su);
   /* compose */
   int x=0; unsigned char *me=calloc(W*Hh+1,1); int ok=1; const unsigned char *p=(unsigned char*)line; int mw=0;
   while(*p){ unsigned c; int l; if(*p<0x80){c=*p;l=1;} else if(*p<0xE0){c=(*p&31)<<6|(p[1]&63);l=2;} else if(*p<0xF0){c=(*p&15)<<12|(p[1]&63)<<6|(p[2]&63);l=3;} else {c=(*p&7)<<18|(p[1]&63)<<12|(p[2]&63)<<6|(p[3]&63);l=4;}
    p+=l; G*g=0;
    if(*p){ unsigned c2=*p; for(int i=0;i<nk;i++) if(kp[i][0]==(int)c&&kp[i][1]==(int)c2){g=&gl[si][base+i]; p++; break;} }
    if(!g) for(int i=0;i<n;i++) if(gl[si][i].cp==c){g=&gl[si][i];break;} if(!g){continue;}
    for(int yy=0;yy<g->h&&yy<Hh;yy++)for(int xx=0;xx<g->w;xx++){int X=x+xx; if(X<W){unsigned char v=g->a[yy*g->w+xx]; if(v>me[yy*W+X]) me[yy*W+X]=v;}}
    if(x+g->w>mw) mw=x+g->w; x+=g->adv; if(0){ unsigned c2; const unsigned char*q=p; if(*q<0x80)c2=*q; else if(*q<0xE0)c2=(*q&31)<<6|(q[1]&63); else if(*q<0xF0)c2=(*q&15)<<12|(q[1]&63)<<6|(q[2]&63); else c2=(*q&7)<<18|(q[1]&63)<<12|(q[2]&63)<<6|(q[3]&63);
      for(int i=0;i<nk;i++) if(kp[i][0]==(int)c&&kp[i][1]==(int)c2){x+=kp[i][2];break;} } }
   if(Hh!=H) ok=0;
   if(W!=(x>mw?x:mw)) ok=0;
   for(int i=0;i<W*Hh&&ok;i++) if(me[i]!=ref[i]) ok=0;
   if(!ok){ if(bad<5) fprintf(stderr,"size %d mismatch: '%s' W=%d sumadv=%d maxw=%d H=%d/%d\n",sizes[si],line,W,x,mw,Hh,H); bad++; }
   free(me); free(ref); }
  fclose(t); printf("size %d: %d glyphs, height %d, %d/%d test strings differ\n",sizes[si],n,H,bad,tot); TTF_CloseFont(f); }
 fclose(o); return 0; }

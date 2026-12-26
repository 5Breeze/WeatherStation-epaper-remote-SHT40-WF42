#include "weather_icons.h"
#include "FS.h"
#include "EPD_drive.h"
#include "EPD_drive_gpio.h"
#include <LittleFS.h>

unsigned char UNICODEbuffer[200];
String fontname;

Duck_EPD::Duck_EPD(){

}

void Duck_EPD::SetFont(FONT fontindex)
{
     FontIndex=fontindex;
     switch (fontindex)
     {
     case 0:
     fontname="/font16";fontwidth=16;fontheight=16;break;
     case 1:
     fontname="/font32";fontwidth=32;fontheight=32;break;
     case 2:
     fontname="/font10";fontwidth=10;fontheight=10;break;
     case 3:
     fontname="/font12";fontwidth=12;fontheight=12;break;
     case 5:
     fontname="/font70";fontwidth=70;fontheight=70;break;
     case 6:
     fontname="/font12num";fontwidth=12;fontheight=12;break;
     case 7:
     fontname="/font24";fontwidth=24;fontheight=24;break;
     case 8:
     fontname="/font8";fontwidth=8;fontheight=8;break;
     case 9:
     fontname="/font100num";fontwidth=100;fontheight=100;break;
     case 11:
     fontname="/weathericon";fontwidth=32;fontheight=32;break;
     case 12:
     fontname="/weathericon80";fontwidth=80;fontheight=80;break;
      case 13:
     fontname="/weathericon32";fontwidth=32;fontheight=32;break;
     case 14:
     fontname="/weathericon50";fontwidth=50;fontheight=50;break;
     }
  }

void Duck_EPD::DrawCircle(int x,int y,int r,bool fill)
  {
    if(fill==0)
    {
      for(int i=0; i<360; i++)
    {
      SetPixel(round(cos(i)*r+x),round(sin(i)*r)+y);

    }
    }
    else
    {
      for(int j=0;j<r;j++)
      {

                for(int i=0; i<360; i++)
            {
              SetPixel(round(cos(i)*j+x),round(sin(i)*j)+y);

            }
        }
      }
 }

void Duck_EPD::DrawBox(byte x,int y, int w, int h)
 {

    for(int i=x;i<x+h;i++)
  {
    DrawXline( y, y+ w-1,  i);
  }

 }

void Duck_EPD::DrawEmptyBox(int x,int y,int w,int h)
{
   DrawXline(y,y+w, x);
   DrawXline(y,y+w, x+h);
   DrawYline(x,x+w, y);
   DrawYline(x,x+w, y+w);

}

void Duck_EPD::DrawChart(int x,int y,int w, int c1, int c2, int c3, int c4, int c5,int c6)
  {

    int percent,sum,max_c=0;
    sum=c1+c2+c3+c4+c5+c6;
    if(sum==0) sum=1;
    max_c=max(c1,max_c);max_c=max(c2,max_c);max_c=max(c3,max_c);
    max_c=max(c4,max_c);max_c=max(c5,max_c);max_c=max(c6,max_c);
    if(max_c==0) max_c=1;
    w=w*sum/(2*max_c);

    SetFont(FONT12);
    DrawUTF(x,y,">0.3um");
    percent=w*c1/sum;
    DrawBox(x+1,y+41,percent,10);
    SetFont(FONT8);
    DrawUTF(x+2,y+41+percent,String(c1));

    SetFont(FONT12);
    DrawUTF(x+12,y,">0.5um");
    percent=w*c2/sum;
    DrawBox(x+13,y+41,percent,10);
    SetFont(FONT8);
    DrawUTF(x+14,y+41+percent,String(c2));

    SetFont(FONT12);
    DrawUTF(x+24,y,">1.0um");
    percent=w*c3/sum;
    DrawBox(x+25,y+41,percent,10);
    SetFont(FONT8);
    DrawUTF(x+26,y+41+percent,String(c3));

    SetFont(FONT12);
    DrawUTF(x+36,y,">2.5um");
    percent=w*c4/sum;
    DrawBox(x+37,y+41,percent,10);
    SetFont(FONT8);
    DrawUTF(x+38,y+41+percent,String(c4));

    SetFont(FONT12);
    DrawUTF(x+48,y,">5.0um");
    percent=w*c5/sum;
    DrawBox(x+49,y+41,percent,10);
    SetFont(FONT8);
    DrawUTF(x+50,y+41+percent,String(c5));

    SetFont(FONT12);
    DrawUTF(x+60,y,">10um");
    percent=w*c6/sum;
    DrawBox(x+61,y+41,percent,10);
    SetFont(FONT8);
    DrawUTF(x+62,y+41+percent,String(c6));

    }

void Duck_EPD::DrawCircleChart(int x,int y,int r,int w,int c1,int c2,int c3)
 {
     int sum=c1+c2+c3;
     if(sum==0) sum=1;
        for(int i=0;i<360;i++)
      {
        SetPixel(-round(cos(M_PI*i/180)*r)+x,round(sin(M_PI*i/180)*r)+y);

      }

      for(int i=0;i<360;i++)
      {
        SetPixel(-round(cos(M_PI*i/180)*(r-w))+x,round(sin(M_PI*i/180)*(r-w))+y);

      }

      for(int i=0;i<c1*360/sum;i++)
      {
        for(int j=0;j<w;j++)
        {
        SetPixel(-round(cos(M_PI*i/180)*(r-j))+x,round(sin(M_PI*i/180)*(r-j))+y);
        }
      }

      for(int i=(c1+c2)*360/sum-1;i<(c1+c2)*360/sum;i++)
      {

        for(int j=0;j<w;j++)
        {
        SetPixel(-round(cos(M_PI*i/180)*(r-j))+x,round(sin(M_PI*i/180)*(r-j))+y);
        }
      }

      for(int i=(c1+c2)*360/sum;i<360;i+=10)
      {

        for(int j=0;j<w;j++)
        {
        SetPixel(-round(cos(M_PI*i/180)*(r-j))+x,round(sin(M_PI*i/180)*(r-j))+y);
        }
      }

      y+=2;
      DrawBox(x-r,y+r+2,8,8);
      SetFont(FONT12);
      DrawUTF(x-r-2,y+r+12,"PM1.0");
      SetFont(FONT12);
      DrawUTF(x-r-2,y+r+12+30,String(c1));

      SetFont(FONT12);
      DrawEmptyBox(x-r+14,y+r+2,8,8);
      DrawUTF(x-r+12,y+r+12,"PM2.5");

      SetFont(FONT12);
      DrawUTF(x-r+12,y+r+12+30,String(c2));
      DrawEmptyBox(x-r+28,y+r+2,8,8);
      for(int i=y+r+2;i<y+r+2+8;i+=2)
        {
          DrawYline(x-r+28,x-r+28+7,i);
          }
      SetFont(FONT12);
      DrawUTF(x-r+26,y+r+12,"PM10");
      SetFont(FONT12);
      DrawUTF(x-r+26,y+r+12+30,String(c3));

  }

int Duck_EPD::getIcon(int weathercodeindex) {
  return weatherIcon(weathercodeindex);
}

void Duck_EPD::DrawWeatherChart(int xmin,int xmax,int ymin,int ymax,int point_n,int show_n,String tmax,String tmin,String code_d,String code_n,String text_d,String text_n,String date,String week)
 {
  if(tmax==",,,,,")
  {
    tmax="5,5,5,5,5,5";
    tmin="2,2,2,2,2,2";
    code_d="0,0,0,0,0,0";
    code_n="0,0,0,0,0,0";
    text_n="晴,晴,晴,晴,晴,晴";
    text_d="晴,晴,晴,晴,晴,晴";
    date="1-1,1-2,1-3,1-4,1-5,1-6";
    week="1,1,1,1,1,1";
    }

  String code_d_a[point_n],code_n_a[point_n],text_d_a[point_n],text_n_a[point_n],date_a[point_n],week_a[point_n];
  int tmax_a[point_n],tmin_a[point_n];
  int min_data=999,max_data=-999;
  int tmin_x_cord[point_n],tmax_x_cord[point_n];

  String temp_min[point_n];
  String temp_max[point_n];
  int j=0,k=0;

  for(int i=0;i<tmin.length() && j<point_n;i++)
  {
    temp_min[j]+=tmin[i];

    if(tmin.charAt(i)==char(',')) j++;

    }

  for(int i=0;i<tmax.length() && k<point_n;i++)
  {

    temp_max[k]+=tmax[i];

    if(tmax.charAt(i)==char(',')) k++;
    }

  j=0;

  for(int i=0;i<code_d.length() && j<point_n;i++)
  {
    code_d_a[j]+=code_d[i];
    if(code_d.charAt(i)==char(',')) j++;
    }

  j=0;

  for(int i=0;i<code_n.length() && j<point_n;i++)
  {
    code_n_a[j]+=code_n[i];
    if(code_n.charAt(i)==char(',')) j++;
    }

   j=0;

   for(int i=0;i<text_d.length() && j<point_n;i++)
  {
    if(text_d.charAt(i)==char(',')) j++;
    else text_d_a[j]+=text_d[i];
    }

   j=0;

   for(int i=0;i<text_n.length() && j<point_n;i++)
  {
    if(text_n.charAt(i)==char(',')) j++;
    else text_n_a[j]+=text_n[i];
    }

   j=0;

   for(int i=0;i<week.length() && j<point_n;i++)
  {
    if(week.charAt(i)==char(',')) j++;
    else week_a[j]+=week[i];
    }
  j=0;
  for(int i=0;i<point_n;i++)
  {
  tmax_a[i]=temp_max[i].toInt();
  tmin_a[i]=temp_min[i].toInt();
  }

  for(int i=0;i<show_n;i++)
  {
    if(tmax_a[i]>max_data) max_data=tmax_a[i];
    if(tmax_a[i]<min_data) min_data=tmax_a[i];
    if(tmin_a[i]>max_data) max_data=tmin_a[i];
    if(tmin_a[i]<min_data) min_data=tmin_a[i];
    }

  if((max_data-min_data)!=0)
  {
  for(int i=0;i<show_n;i++)
  {
    tmin_x_cord[i]=xmax-((xmax-xmin)*(tmin_a[i]-min_data)/(max_data-min_data));
    tmax_x_cord[i]=xmax-((xmax-xmin)*(tmax_a[i]-min_data)/(max_data-min_data));
    }
  }
  else {
    for (int i=0; i<show_n; ++i) {
      tmin_x_cord[i] = tmax_x_cord[i] = (xmin+xmax)/2;
    }
  }

  int dy=(ymax-ymin)/(show_n-1);

  for(int i=0;i<show_n-1;i++)
  {
      DrawLine(tmin_x_cord[i],ymin+dy*i,tmin_x_cord[i+1],ymin+dy*(i+1));
      DrawLine(tmax_x_cord[i],ymin+dy*i,tmax_x_cord[i+1],ymin+dy*(i+1));

  }

 for(int i=0;i<show_n;i++)
  {
      DrawCircle(tmin_x_cord[i],ymin+dy*i,3,1);
      DrawCircle(tmax_x_cord[i],ymin+dy*i,3,1);
      SetFont(FONT12);fontscale=1;

      DrawUTF(tmax_x_cord[i]-14,ymin+dy*i-3*(String(tmax_a[i]).length()+1),String(tmax_a[i])+"°");
      DrawUTF(tmin_x_cord[i]+2,ymin+dy*i-3*(String(tmax_a[i]).length()+1),String(tmin_a[i])+"°");

      SetFont(ICON32);DrawUTF(xmin-44,ymin+dy*i-16,String(char(getIcon(code_d_a[i].toInt()))));
      SetFont(FONT12);DrawUTF(xmin-56,ymin+dy*i-2*text_d_a[i].length(),text_d_a[i]);
      DrawUTF(xmin-82,ymin+dy*i-2*week_a[i].length(),week_a[i]);

      SetFont(ICON32);DrawUTF(xmax+14,ymin+dy*i-16,String(char(getIcon(code_n_a[i].toInt()))));
      SetFont(FONT12);DrawUTF(xmax+46,ymin+dy*i-2*text_n_a[i].length(),text_n_a[i]);

  }

    Inverse(xmin-83,xmin-69,0,400);
  }

void Duck_EPD::DrawXline(int start,int end, int x)
  {
    for(int i=start;i<=end;i++)
    {
      SetPixel(x,i);
      }
  }

void Duck_EPD::DrawYline(int start,int end,  int y)
  {
    for(int i=start;i<=end;i++)
    {
      SetPixel(i,y);
      }
  }

void Duck_EPD::DrawLine(int xstart,int ystart, int xend,int yend)
{

  int dx=abs(xend-xstart);int dy=abs(yend-ystart);
  if(dx>=dy)
  {
    if(xend>xstart)
    {
        for(int i=xstart;i<=xend;i++)
      {
        SetPixel(i,round((i-xstart)*(yend-ystart)/(xend-xstart))+ystart);
      }
    }
    else
    {
        for(int i=xstart;i>=xend;i--)
      {
        SetPixel(i,round((i-xstart)*(yend-ystart)/(xend-xstart))+ystart);
      }

      }
  }

  else
  {
    if(yend>ystart)
    {
    for(int i=ystart;i<=yend;i++)
    {
      SetPixel(round((i-ystart)*(xend-xstart)/(yend-ystart))+xstart,i);
    }
    }
    else
    {
      for(int i=ystart;i>=yend;i--)
    {
      SetPixel(round((i-ystart)*(xend-xstart)/(yend-ystart))+xstart,i);
    }

      }
    }
  }

void Duck_EPD::Inverse(int xStart,int xEnd,int yStart,int yEnd)
{
  for(int i=0;i<(xEnd-xStart);i++)
  {
    for(int j=0;j<(yEnd-yStart);j++)
    {
      InversePixel(xStart+i,yStart+j);
      }

    }

  }

void Duck_EPD::DrawUTF(int16_t x,int16_t y,String code)
{
  char buffer[200];
  code.toCharArray(buffer,200);
  DrawUTF(x,y,fontwidth,fontheight,(unsigned char *)buffer);
  }

void Duck_EPD::DrawUTF(int16_t x,int16_t y,byte width,byte height,unsigned char *code)
{
  int charcount;
  charcount=UTFtoUNICODE((unsigned char*)code);
  DrawUnicodeStr(x,y,width,height,charcount,(unsigned char *)UNICODEbuffer);

  }

int Duck_EPD::UTFtoUNICODE(unsigned char *code)
{
  int i=0;int charcount=0;
  while(code[i]!='\0' && charcount < int(sizeof(UNICODEbuffer)/2)-1)
  {

    if(code[i]<=0x7f)
    {

      UNICODEbuffer[charcount*2]=0x00;
      UNICODEbuffer[charcount*2+1]=code[i];

      i++;charcount++;

      }
    else if((code[i]&0xe0)==0xc0)
    {

      UNICODEbuffer[charcount*2+1]=(code[i]<<6)+(code[i+1]&0x3f);
      UNICODEbuffer[charcount*2]=(code[i]>>2)&0x07;
      i+=2;charcount++;

      }
     else if((code[i]&0xf0)==0xe0)
    {

      UNICODEbuffer[charcount*2+1]=(code[i+1]<<6)+(code[i+2]&0x7f);
      UNICODEbuffer[charcount*2]=(code[i]<<4)+((code[i+1]>>2)&0x0f);

        i+=3;charcount++;
      }
     else
     {
      return 0;}
  }
  UNICODEbuffer[charcount*2]='\0';
  return charcount;
  }

void Duck_EPD::DrawUnicodeChar(int16_t x,int16_t y,byte width,byte height,unsigned char *code)
 {

  int offset;
  int sizeofsinglechar;
  if (height%8==0) sizeofsinglechar=(height/8)*width;
  else sizeofsinglechar=(height/8+1)*width;
 offset=(code[0]*0x100+code[1])*sizeofsinglechar;

  File f=LittleFS.open(fontname,"r");
  f.seek(offset,SeekSet);
  char zi[sizeofsinglechar];
  f.readBytes(zi,sizeofsinglechar);

   if (offset<0xff*sizeofsinglechar && FontIndex<10)
   {drawXbm(x,y,width,height,(unsigned char *)zi); }
   else  {drawXbm(x,y,width,height,(unsigned char *)zi);}

}

void Duck_EPD::DrawUnicodeStr(int16_t x,int16_t y,byte width,byte height,byte strlength,unsigned char *code)
{
  int ymax=yDot;

  ymax=400;

  CurrentCursor=0;
   int sizeofsinglechar;
  if (height%8==0) sizeofsinglechar=(height/8)*width;
  else sizeofsinglechar=(height/8+1)*width;
  int ymove=0;
  int xmove=0;
  strlength*=2;
  int i=0;
  while(i<strlength)
  {
      int offset;
      offset=(code[i]*0x100+code[i+1])*sizeofsinglechar;
      if (offset<0xff*sizeofsinglechar&&fontscale==1)
      {

      DrawUnicodeChar(x+xmove,y+ymove,width,height,(unsigned char *)code+i);
      ymove+=CurrentCursor+1;
      if((y+ymove+width/2)>=ymax-1) {xmove+=height+1;ymove=0;CurrentCursor=0;}
      }
     else if(offset<0xff*sizeofsinglechar&&fontscale==2)
     {
      DrawUnicodeChar(x+xmove,y+ymove,width,height,(unsigned char *)code+i);
      ymove+=CurrentCursor+2;
      if((y+ymove+width)>=ymax-1) {xmove+=height+1;ymove=0;CurrentCursor=0;}
      }
    else if(fontscale==2)
    {
      DrawUnicodeChar(x+xmove,y+ymove,width,height,(unsigned char *)code+i);
      ymove+=width*2;
      if((y+ymove+width*2)>=ymax-1) {xmove+=height*2+2;ymove=0;CurrentCursor=0;}
      }
    else
    {
      DrawUnicodeChar(x+xmove,y+ymove,width,height,(unsigned char *)code+i);
      ymove+=width;
      if((y+ymove+width)>=ymax-1) {xmove+=height+1;ymove=0;CurrentCursor=0;}
      }
    i++;i++;
    }

  }

void Duck_EPD::drawXbm(int16_t xMove, int16_t yMove, int16_t width, int16_t height,unsigned char *xbm) {
  int16_t heightInXbm = (height + 7) / 8;
  uint8_t Data;
  for(int16_t x = 0; x < width; x++) {
    for(int16_t y = 0; y < height; y++ ) {
      if (y & 7) {
        Data <<= 1;
      } else {
        Data = xbm[(y / 8) + x * heightInXbm];
      }

      if (((Data & 0x80)>>7)) {
       if(fontscale==1) {SetPixel(xMove + y, yMove + x);CurrentCursor=x;}
       if(fontscale==2) {SetPixel(xMove + y*2, yMove + x*2);SetPixel(xMove + y*2+1, yMove + x*2);SetPixel(xMove + y*2, yMove + x*2+1);SetPixel(xMove + y*2+1, yMove + x*2+1);CurrentCursor=x*2;}

      }
    }
  }
}

void Duck_EPD::DrawXbm_P(int16_t xMove, int16_t yMove, int16_t width, int16_t height,const unsigned char *xbm) {
 int16_t heightInXbm = (height + 7) / 8;
 uint8_t Data;

  for(int16_t x = 0; x < width; x++) {
    for(int16_t y = 0; y < height; y++ ) {
      if (y & 7) {
        Data <<= 1;
      } else {
        Data = pgm_read_byte(xbm+(y / 8) + x * heightInXbm);
      }

      if (((Data & 0x80)>>7)) {
       if(fontscale==1) {SetPixel(xMove + y, yMove + x);CurrentCursor=x;}
       if(fontscale==2) {SetPixel(xMove + y*2, yMove + x*2);SetPixel(xMove + y*2+1, yMove + x*2);SetPixel(xMove + y*2, yMove + x*2+1);SetPixel(xMove + y*2+1, yMove + x*2+1);}
      }
    }
  }
}

void Duck_EPD::SetPixel(int16_t x, int16_t y)
{

    int16_t temp=x;
    x=y;y=yDot-1-temp;
    if(x<xDot&&y<yDot)  EPDbuffer[x/8+y*xDot/8]&=~(0x80>>x%8) ;

  }

void Duck_EPD::InversePixel(int16_t x, int16_t y)
{

    int16_t temp=x;
    x=y;y=yDot-1-temp;
    if(x<xDot&&y<yDot)  EPDbuffer[x/8+y*xDot/8]^=(0x80>>x%8) ;

  }

void Duck_EPD::clearbuffer()
{

  for(int i=0;i<(xDot*yDot/8);i++) EPDbuffer[i]=0xff;
  }

unsigned char Duck_EPD::ReadBusy(void)
{
  unsigned long i=0;
  for(i=0;i<100;i++){

if(READ_EPD_BUSY!=0) {

      	return 1;
      }

	  delay(2);

  }
  return 0;
}

unsigned char Duck_EPD::ReadBusy_long(void)
{
  unsigned long i=0;
  for(i=0;i<2000;i++){

if(READ_EPD_BUSY!=0) {

        return 1;
      }

    delay(2);

  }
  return 0;
}

void Duck_EPD::EPD_WriteCMD(unsigned char command)
{

	EPD_CS_0;
	EPD_DC_0;
	SPI_Write(command);
	EPD_CS_1;
}

void Duck_EPD::EPD_WriteData (unsigned char Data)
{

  EPD_CS_0;
  EPD_DC_1;
  SPI_Write(Data);
  EPD_CS_1;
}

void Duck_EPD::deepsleep(void)
{

	  ReadBusy_long();
	  EPD_WriteCMD(0x50);
	  EPD_WriteData (0xf7);
	  EPD_WriteCMD(0x02);
	  EPD_WriteCMD(0x07);
	  EPD_WriteData(0xa5);

}

void Duck_EPD::EPD_Write(unsigned char *value, unsigned char Datalen)
{

	unsigned char i = 0;
	unsigned char *ptemp;
	ptemp = value;

  ReadBusy();

	EPD_CS_0;
	EPD_DC_0;
	SPI_Write(*ptemp);
	ptemp++;
	EPD_DC_1;
	for(i= 0;i<Datalen-1;i++){
		SPI_Write(*ptemp);
		ptemp++;
	}
	EPD_CS_1;
}

void Duck_EPD::EPD_WriteDispRam(unsigned int XSize,unsigned int YSize,unsigned char *Dispbuff,unsigned int offset,byte label)
{

	int i = 0,j = 0;

  EPD_CS_0;
  EPD_DC_0;
  SPI_Write(0x13);

	EPD_DC_1;

  if(label!=1)
  {
    for(i=0;i<YSize;i++){
    for(j=0;j<XSize;j++){
      SPI_Write(label);

       }
     }

    }
  else
  {
    Dispbuff+=offset;
	for(i=0;i<YSize;i++){
		for(j=0;j<XSize;j++){
			SPI_Write(*Dispbuff);
			Dispbuff++;
		}
   Dispbuff+=xDot/8-XSize;
	}
  }

	EPD_CS_1;

}

void Duck_EPD::EPD_WriteDispRam_Old(unsigned int XSize,unsigned int YSize,unsigned char *Dispbuff,unsigned int offset,byte label)
{

  int i = 0,j = 0;

  ReadBusy();
  EPD_CS_0;
  EPD_DC_0;
  SPI_Write(0x10);

  EPD_DC_1;

  if(label!=1)
  {
    for(i=0;i<YSize;i++){
    for(j=0;j<XSize;j++){
      SPI_Write(label);

       }
     }

    }
  else
  {
    Dispbuff+=offset;
  for(i=0;i<YSize;i++){
    for(j=0;j<XSize;j++){
      SPI_Write(*Dispbuff);
      Dispbuff++;
    }
   Dispbuff+=xDot/8-XSize;
  }
  }

  EPD_CS_1;

}

void Duck_EPD::EPD_Init(void)
{
  EPD_RST_0;
  driver_delay_xms(10);
  EPD_RST_1;

     EPD_WriteCMD(0x01);
     EPD_WriteData (0x03);
     EPD_WriteData (0x00);
     EPD_WriteData (0x2f);
     EPD_WriteData (0x2f);
     EPD_WriteData (0xff);

     EPD_WriteCMD(0x06);
     EPD_WriteData (0x17);
     EPD_WriteData (0x17);
     EPD_WriteData (0x17);

     EPD_WriteCMD(0x04);
     ReadBusy();

     EPD_WriteCMD(0x00);
     if(accX>0)
     EPD_WriteData (0xb7);
     else
     EPD_WriteData (0xbb);

     EPD_WriteData (0x0b);

     EPD_WriteCMD(0x30);
     EPD_WriteData (0x3c);

     EPD_WriteCMD(0X82);
     EPD_WriteData (0x12);

     EPD_WriteCMD(0X50);
     EPD_WriteData (0x97);

}

void Duck_EPD::EPD_Update(void)
{

  	EPD_WriteCMD(0x12);

}

void Duck_EPD::EPD_init_Full(void)
{
  EPD_Init();

  EPD_Write((unsigned char *)lut_vcomDC,sizeof(lut_vcomDC));
  EPD_Write((unsigned char *)lut_ww,sizeof(lut_ww));
  EPD_Write((unsigned char *)lut_bw,sizeof(lut_bw));
  EPD_Write((unsigned char *)lut_wb,sizeof(lut_wb));
  EPD_Write((unsigned char *)lut_bb,sizeof(lut_bb));

  EPD_Write((unsigned char *)lut_wf42_vcomDC,sizeof(lut_wf42_vcomDC));
  EPD_Write((unsigned char *)lut_wf42_ww,sizeof(lut_wf42_ww));
  EPD_Write((unsigned char *)lut_wf42_bw,sizeof(lut_wf42_bw));
  EPD_Write((unsigned char *)lut_wf42_wb,sizeof(lut_wf42_wb));
  EPD_Write((unsigned char *)lut_wf42_bb,sizeof(lut_wf42_bb));

}

void Duck_EPD::EPD_Dis_Full(unsigned char *DisBuffer,unsigned char Label)
{

	if(Label == 2){
    EPD_WriteDispRam(xDot/8, yDot,(unsigned char *)DisBuffer,0, 0xff);
  }
  else if(Label==3)
  {
    EPD_WriteDispRam(xDot/8, yDot, (unsigned char *)DisBuffer,0,0x00);
    }
  else{
		EPD_WriteDispRam(xDot/8, yDot, (unsigned char *)DisBuffer,0,1);
	}
  ReadBusy_long();

	EPD_Update();
  ReadBusy_long();ReadBusy_long();ReadBusy_long();
  EPD_WriteDispRam_Old(xDot/8, yDot, (unsigned char *)DisBuffer,0,1);

}

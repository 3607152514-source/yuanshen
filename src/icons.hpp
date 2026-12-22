void extraIcon(HDC dc,int id,int x,int y) {
  auto p=[&](int a,int b)->POINT{return {x+px(a),y+px(b)};};
  auto l=[&](int a,int b,int c,int d,COLORREF ink,int w=2){
    line(dc,x+px(a),y+px(b),x+px(c),y+px(d),ink,w);
  };
  auto ring=[&](int a,int b,COLORREF ink){
    auto pen=CreatePen(PS_SOLID,max(1,px(2)),ink);
    auto old=SelectObject(dc,pen),brush=SelectObject(dc,GetStockObject(HOLLOW_BRUSH));
    Ellipse(dc,x-px(a),y-px(b),x+px(a)+1,y+px(b)+1);
    SelectObject(dc,old);SelectObject(dc,brush);DeleteObject(pen);
  };
  const auto gold=RGB(255,198,96),coral=RGB(255,105,68),pink=RGB(255,146,191),
    sky=RGB(104,201,255),lilac=RGB(183,143,255);
  switch(id) {
    case Genie:
      poly(dc,indigo,{p(-11,-8),p(6,-8),p(5,0),p(10,8),p(5,8),p(-5,1)});
      l(-10,-7,6,-7,sky);l(3,10,11,10,mint);break;
    case GravityPull:
      for(int i=0;i<15;i++){
        auto q=[&](int k){float a=k*.36f;return p(int((12-.67*k)*cosf(a)),int((12-.67*k)*sinf(a)));};
        auto a=q(i),b=q(i+1);line(dc,a.x,a.y,b.x,b.y,i<7?lilac:fg,2);
      }break;
    case SilkPull:
      poly(dc,lilac,{p(-11,1),p(-5,-6),p(4,-2),p(11,-8),p(7,4),p(1,8),p(-7,4)});
      l(-7,-1,1,3,fg);l(1,3,8,-3,fg);break;
    case Magnet:
      l(-8,-7,-8,6,coral,4);l(-8,6,6,6,coral,4);l(6,6,6,-7,coral,4);
      l(-8,-9,-8,-4,fg,4);l(6,-9,6,-4,fg,4);break;
    case FoldSpace:
      poly(dc,indigo,{p(-10,-6),p(0,-10),p(10,-5),p(10,9),p(-10,6)});
      poly(dc,sky,{p(-10,-6),p(0,-10),p(0,9),p(-10,6)});l(0,-10,0,9,fg,1);break;
    case Membrane:
      poly(dc,mint,{p(-10,-7),p(0,-4),p(10,-9),p(6,0),p(9,9),p(0,6),p(-9,9),p(-6,0)});break;
    case Droplet:
      poly(dc,sky,{p(1,-11),p(8,2),p(7,7),p(1,10),p(-5,8),p(-8,3)});l(-4,2,-2,6,fg);break;
    case PaperHome:
      poly(dc,fg,{p(-10,-7),p(11,7),p(-9,4),p(-4,0)});
      poly(dc,indigo,{p(-4,0),p(11,7),p(-2,9)});break;
    case ReturnPetal:
      poly(dc,pink,{p(-9,8),p(-7,-2),p(2,-6),p(3,0),p(8,-1),p(5,5)});
      l(-9,8,0,1,fg,1);dot(dc,x+px(8),y-px(7),px(2),pink);break;
    case ReturnWave:
      ring(11,6,sky);ring(6,3,indigo);l(0,-11,0,-3,mint);break;
    case PetalWind:
      poly(dc,pink,{p(-9,6),p(-8,-1),p(0,-7),p(6,-8),p(6,-2),p(10,-2),p(4,4),p(-5,8)});
      l(-7,6,2,-2,fg,1);dot(dc,x+px(8),y+px(6),px(2),fg);break;
    case SpringWave:
      ring(10,6,indigo);ring(6,3,sky);dot(dc,x+px(5),y-px(6),px(3),mint);break;
    case QuickDraw:
      l(-10,6,9,-4,sky,4);l(-12,7,12,-6,fg,1);
      l(4,-7,4,1,mint,1);break;
    case FlameTide:
      poly(dc,coral,{p(-10,4),p(-6,-6),p(-3,1),p(3,-11),p(5,-2),p(10,-5),p(7,7),p(-2,10)});
      poly(dc,gold,{p(-6,6),p(1,-3),p(6,6),p(0,9)});break;
    case PanelWave:
      for(int a=0;a<3;a++)for(int b=0;b<3;b++){
        int u=a*7-10,v=b*7-10;
        poly(dc,a+b==2?fg:a>b?sky:indigo,{p(u,v+1),p(u+5,v),p(u+6,v+5),p(u+1,v+6)});
      }break;
    case SoftClose:
      box(dc,{x-px(10),y-px(9),x+px(11),y+px(10)},RGB(30,48,66),sky,6);
      box(dc,{x-px(6),y-px(5),x+px(7),y+px(6)},RGB(45,89,99),mint,4);
      break;
    case Still:
      for(int k=0;k<4;k++)
        l(-9,k*5-7,9-k*2,k*5-7,k==0?fg:k==1?sky:k==2?indigo:RGB(80,100,153));
      break;
    case Defocus:
      ring(10,8,RGB(94,102,164));ring(7,6,lilac);dot(dc,x,y,px(3),fg);break;
    case Drift:
      l(-9,-8,9,-8,RGB(61,108,139));l(-8,-3,8,-3,sky);
      l(0,1,0,10,mint);l(-5,5,0,10,mint);l(0,10,5,5,mint);break;
    case Feather:
      for(int k=-2;k<=2;k++)
        l(4*k,-9+abs(k)*2,4*k,9-abs(k)*2,k==0?fg:abs(k)==1?mint:RGB(70,137,147));
      break;
    case Peel:
      poly(dc,RGB(206,228,242),{p(-9,-10),p(2,-10),p(9,-3),p(9,10),p(-9,10)});
      poly(dc,RGB(95,133,176),{p(-1,-7),p(8,0),p(-1,2)});
      poly(dc,fg,{p(2,-10),p(1,-2),p(9,-3)});
      l(-6,5,3,5,card,1);break;
    case Incinerate:
      poly(dc,RGB(230,213,179),{p(-9,-9),p(6,-9),p(8,-6),p(3,-2),p(5,1),p(-2,3),p(-5,9),p(-9,9)});
      l(-6,-5,2,-5,card,1);l(-6,-1,-1,-1,card,1);
      poly(dc,coral,{p(-2,9),p(0,5),p(6,3),p(9,-3),p(10,6),p(5,10)});
      l(3,8,7,5,gold,2);break;
    case Ember:
      poly(dc,coral,{p(-8,0),p(-5,-5),p(-4,0),p(1,-12),p(8,-1),p(7,6),p(2,10),p(-5,8)});
      poly(dc,gold,{p(-4,4),p(1,-4),p(4,4),p(1,10),p(-3,8)});break;
    case Mirror:
      poly(dc,sky,{p(-10,-8),p(-1,-10),p(-2,1)});
      poly(dc,fg,{p(1,-9),p(10,-6),p(0,1)});
      poly(dc,indigo,{p(2,3),p(10,-3),p(8,8)});
      poly(dc,mint,{p(-8,-2),p(-2,3),p(-4,10)});break;
    case Sakura:
      for(int j=0;j<5;j++){
        float a=j*1.256637f;
        dot(dc,x+px(6*sinf(a)),y-px(6*cosf(a)),px(4),j%2?pink:RGB(255,190,216));
      }
      dot(dc,x,y,px(3),gold);break;
    case Pixels:
      for(int j=0;j<3;j++)for(int k=0;k<3;k++){
        auto a=p(6*j-9+(k==0?j:0),6*k-8-(j==2?2:0));
        fill(dc,{a.x,a.y,a.x+px(4),a.y+px(4)},j==k?mint:j==2?sky:indigo);
      } break;
    case Glitch:
      l(-8,-7,7,-7,mint,3);l(-11,-2,4,-2,pink,3);l(-3,2,10,2,mint,3);l(-8,7,6,7,pink,3);break;
    case CRT:
      box(dc,{x-px(11),y-px(8),x+px(11),y+px(8)},bg,sky,4);
      l(-8,0,8,0,mint);dot(dc,x,y,px(2),fg);break;
    case Ripple:
      ring(11,6,indigo);ring(6,3,sky);dot(dc,x,y-px(8),px(2),mint);break;
    case Thunder:
      poly(dc,lilac,{p(-7,2),p(4,-12),p(1,-2),p(8,-2),p(-5,12),p(-2,2)});
      l(-3,0,3,0,fg);break;
    case Accordion:
      for(int j=-2;j<2;j++){
        int u=j*5,v=j%2?2:-2;
        poly(dc,j%2?gold:coral,{p(u,-7+v),p(u+5,-7-v),p(u+5,7-v),p(u,7+v)});
      }break;
    case Shredder:
      l(-10,-6,10,-6,sky,3);
      for(int j=-2;j<=2;j++)l(j*4,-3,j*4,6+(j+3)%3*2,j%2?mint:fg);break;
    case Eclipse:
      ring(8,8,gold);l(-11,0,-5,0,fg);l(0,-11,0,-6,coral);l(6,0,11,0,coral);break;
    case PaperPlane:
      poly(dc,fg,{p(-11,0),p(11,-9),p(-2,4)});
      poly(dc,sky,{p(-1,5),p(11,-9),p(5,10)});break;
    case PaperBall:
      poly(dc,fg,{p(-10,-3),p(-5,-9),p(4,-10),p(10,-3),p(8,6),p(1,10),p(-8,6)});
      poly(dc,indigo,{p(-10,-3),p(-3,1),p(1,10),p(-8,6)});
      poly(dc,sky,{p(4,-10),p(2,-1),p(-5,-9)});
      poly(dc,sky,{p(10,-3),p(-3,1),p(8,6)});break;
  }
}

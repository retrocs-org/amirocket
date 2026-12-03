#!/usr/bin/env python3
"""Draw original monochrome composer glyphs as classic native Amiga images."""
from pathlib import Path
from PIL import Image,ImageDraw
names=['emoji','bold','italic','strike','inline','block','link','attach','find','send','account','members','mention','info','more','logs']
ids=['G_EMOJI','G_BOLD','G_ITALIC','G_STRIKE','G_INLINECODE','G_CODEBLOCK','G_LINK','G_UPLOAD','G_SEARCH','G_SEND']
labels=['Choose emoji (search and categories)','Bold','Italic','Strike through','Inline code','Code block','Insert link','Attach a file','Search messages in this conversation','Send message (Enter)']
lines=['/* Generated original composer glyphs. tools/toolbar/generate.py */']
for name in names:
 im=Image.new('1',(16,16));d=ImageDraw.Draw(im)
 if name=='emoji':
  d.ellipse((1,1,14,14),outline=1);d.point((5,6),fill=1);d.point((10,6),fill=1);d.arc((4,5,11,11),15,165,fill=1)
 elif name=='bold':
  d.line((4,2,4,13),fill=1,width=2);d.line((4,2,9,2),fill=1,width=2);d.line((4,7,10,7),fill=1,width=2);d.line((4,13,9,13),fill=1,width=2);d.arc((6,2,12,8),270,90,fill=1,width=2);d.arc((6,7,13,13),270,90,fill=1,width=2)
 elif name=='italic':
  d.line((6,2,13,2),fill=1);d.line((3,13,10,13),fill=1);d.line((10,2,6,13),fill=1,width=2)
 elif name=='strike':
  d.arc((4,2,11,8),70,290,fill=1);d.arc((4,7,11,13),250,110,fill=1);d.line((1,8,14,8),fill=1)
 elif name in ('inline','block'):
  if name=='block':d.rectangle((0,0,15,15),outline=1)
  d.line([(5,4),(2,8),(5,11)],fill=1);d.line([(11,4),(14,8),(11,11)],fill=1);d.line((9,3,7,12),fill=1)
 elif name=='link':
  d.rounded_rectangle((1,7,9,13),radius=3,outline=1);d.rounded_rectangle((7,2,14,8),radius=3,outline=1);d.line((5,10,11,5),fill=1,width=2)
 elif name=='attach':
  d.line([(5,11),(11,4),(13,4),(14,6),(6,14),(3,14),(1,12),(1,9),(9,1),(12,1)],fill=1);d.line([(5,11),(4,10),(10,4)],fill=1)
 elif name=='account':
  d.ellipse((5,1,10,6),outline=1);d.arc((2,8,13,19),180,360,fill=1);d.line((2,13,13,13),fill=1)
 elif name=='members':
  d.ellipse((2,1,7,6),outline=1);d.ellipse((10,2,14,6),outline=1);d.arc((0,8,10,19),180,360,fill=1);d.line((0,13,10,13),fill=1);d.arc((9,8,15,17),190,350,fill=1)
 elif name=='mention':
  d.ellipse((1,1,14,14),outline=1);d.ellipse((5,5,10,10),outline=1);d.line([(10,4),(10,10),(13,10)],fill=1)
 elif name=='info':
  d.ellipse((1,1,14,14),outline=1);d.point((8,4),fill=1);d.line((8,7,8,11),fill=1);d.line((6,11,10,11),fill=1)
 elif name=='more':
  for x in (3,8,13):d.ellipse((x-1,7,x+1,9),fill=1)
 elif name=='logs':
  d.line([(3,1),(9,1),(12,4),(12,14),(3,14),(3,1)],fill=1);d.line([(9,1),(9,4),(12,4)],fill=1)
  for y in (6,9,12):d.line((5,y,10,y),fill=1)
 elif name=='find':d.ellipse((1,1,10,10),outline=1);d.line((9,9,14,14),fill=1,width=2)
 else:d.polygon([(1,5),(14,1),(11,14),(7,9)],outline=1);d.line((7,9,14,1),fill=1)
 rows=[sum((1<<(15-x)) for x in range(16) if im.getpixel((x,y))) for y in range(16)]
 lines+=['static UWORD tool_'+name+'_bits[]={'+','.join('0x%04x'%x for x in rows)+'};','static struct Image tool_'+name+'_image'+(' __attribute__((unused))' if name in ('send','logs') else '')+'={0,0,16,16,1,tool_'+name+'_bits,1,0,NULL};']
lines+=['static struct HintInfo composer_hints[]={','{G_ROOMS,-1,(STRPTR)sidebar_help,0},','{G_ROOMHDR,-1,(STRPTR)header_help,0},']
for id,label in zip(ids,labels):lines.append('{'+id+',-1,(STRPTR)"'+label+'",0},')
for id,label in [('G_ROOMMORE','Room tools and navigation'),('G_FORMATMORE','Formatting actions'),('G_MYSTATUS','Change your status for this workspace'),('G_MEMBERS','Show or hide room members'),('G_MEMBERMODESEARCH','Search messages in this channel'),('G_MEMBERMODEFILES','Channel attachments'),('G_MEMBERMODEMENTIONS','Your mentions in this channel'),('G_MEMBERMODEINFO','Room information'),('G_MEMBERFILTER','Search members; press Enter'),('G_MEMBERONLINE','Only online members'),('G_MEMBERPREV','Previous members page'),('G_MEMBERNEXT','Next members page'),('G_MEMBERCLOSE','Close members sidebar')]:lines.append('{'+id+',-1,(STRPTR)\"'+label+'\",0},')
lines+=['{-1,-1,NULL,0}};','static Object *composer_button(int id,struct Image *image,const char *help)','{return NewObject(G.access_button_class,NULL,GA_ID,id,GA_RelVerify,TRUE,GA_TabCycle,TRUE,GA_Image,(ULONG)accessible_icon(image),GA_GadgetHelpText,(ULONG)help,GA_Width,accessible_button_size(),GA_Height,accessible_button_size(),BUTTON_BevelStyle,BVS_NONE,TAG_END);}']
Path('src/amiga/composer_icons.inc').write_text('\n'.join(lines)+'\n')

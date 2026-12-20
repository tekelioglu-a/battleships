#!/usr/bin/env python3
"""Generate the original Stage 12 art and PCM sound library.

No external artwork, recordings, fonts, or ship plans are used. Rendering
and synthesis are deterministic given the installed Pillow/NumPy versions.
The checked-in PNG/WAV files are sufficient for ordinary Qt builds.
"""
from pathlib import Path
import wave
import numpy as np
from PIL import Image, ImageDraw, ImageFilter

ROOT = Path(__file__).resolve().parents[1] / "resources"
GRAPHICS = ROOT / "graphics"
SOUNDS = ROOT / "sounds"
RNG = np.random.default_rng(1200)
CELL = 160
RATE = 44100


def ocean():
    """Layer low-amplitude, multi-scale wave noise into calm blue water."""
    size = 640
    y, x = np.mgrid[0:size, 0:size] / size
    waves = (0.9 * np.sin(2*np.pi*(11*x + 7*y) + 2*np.sin(2*np.pi*(2*x-3*y)))
             + 0.5*np.sin(2*np.pi*(31*x - 12*y) + 2*np.sin(2*np.pi*(4*x+2*y)))
             + 0.22*np.sin(2*np.pi*(76*x+22*y)))
    grain = RNG.normal(0, 0.6, (size, size))
    base = np.array([20., 58., 79.])
    pixels = base + (waves+grain)[..., None] * np.array([2.6, 3.7, 4.4])
    Image.fromarray(np.uint8(np.clip(pixels, 0, 255))).save(GRAPHICS/"ocean.png")


def ship(name, length):
    """Draw a fictional overhead ship: horizontal, bow right, padded to the cells.

    Separate hull, deck, shadow, equipment, markings and highlights create a
    legible silhouette at normal board size without relying on a photo.
    """
    w, h = CELL*length, CELL
    im = Image.new("RGBA", (w, h))
    d = ImageDraw.Draw(im)
    # Broad deck on carriers; narrower, rounded submarine hull. Other
    # ships have distinct deck equipment, hull proportions and superstructures.
    cy = h/2
    left, right = 12, w-12
    body = 46 if name == "carrier" else 62 if name == "battleship" else 52
    if name == "submarine":
        body = 45
        hull = [(left,cy),(left+34,cy-body*.72),(left+70,cy-body),
                (right-65,cy-body),(right-25,cy-body*.48),(right,cy),
                (right-25,cy+body*.48),(right-65,cy+body),
                (left+70,cy+body),(left+34,cy+body*.72)]
    else:
        hull = [(left,cy-body*.60),(left+20,cy-body),(right-80,cy-body),
                (right-36,cy-body*.62),(right,cy),
                (right-36,cy+body*.62),(right-80,cy+body),
                (left+20,cy+body),(left,cy+body*.60)]
    # Soft contact shadow under the hull and a crisp dark rim.
    shadow = Image.new("RGBA", im.size)
    ImageDraw.Draw(shadow).polygon([(a+2,b+5) for a,b in hull], fill=(0,0,0,180))
    im.alpha_composite(shadow.filter(ImageFilter.GaussianBlur(5)))
    d.polygon(hull, fill="#324852", outline="#b7cdd5", width=3 if name == "carrier" else 6)
    deck = [(w/2+(a-w/2)*.965,cy+(b-cy)*.80) for a,b in hull]
    # Give each silhouette a distinct subdued deck tone without relying on
    # colour alone: fittings and profile also differ conspicuously.
    deck_colors = {"carrier":"#899ca2", "battleship":"#9ca5a4",
                   "cruiser":"#8fb2be", "destroyer":"#b5c9cb",
                   "submarine":"#506b79"}
    d.polygon(deck,fill=deck_colors[name],outline="#4b626e",
              width=2 if name == "carrier" else 5)
    # Directional highlights and faint horizontal deck seams.
    d.line([(left+30,cy-body*.76),(right-83,cy-body*.76)], fill="#c9d9dc", width=3)
    d.line([(left+30,cy+body*.76),(right-83,cy+body*.76)], fill="#586c73", width=3)
    for position in range(45,w-65,24 if name == "carrier" else 64):
        d.line([(position,cy-body*.64),(position,cy+body*.64)],fill=(105,126,135,255),width=1)

    def block(cx, yy, ww, hh, top="#b4c5ca"):
        """Draw a raised deck fitting with a three-pixel shaded side."""
        d.rounded_rectangle((cx-ww/2+3,yy-hh/2+4,cx+ww/2+3,yy+hh/2+4),
                            radius=4,fill="#354d59")
        d.rounded_rectangle((cx-ww/2,yy-hh/2,cx+ww/2,yy+hh/2),
                            radius=4,fill=top,outline="#455e6a",width=2)
        d.line([(cx-ww/2+4,yy-hh/2+3),(cx+ww/2-4,yy-hh/2+3)],fill="#d4e0e2",width=2)

    def turret(cx, scale=1.0, direction=1, barrels=2):
        """Bold circular turret and broad barrels that remain visible at VGA."""
        r=27*scale
        d.ellipse((cx-r,cy-r,cx+r,cy+r),fill="#334853",
                  outline="#e2eeee",width=5)
        block(cx,cy,39*scale,30*scale,"#d0dfe1")
        for offset in np.linspace(-11,11,barrels):
            a=(cx+direction*10*scale,cy+offset*scale)
            b=(cx+direction*51*scale,cy+offset*scale)
            d.line([a,b],fill="#30444d",width=max(5,int(10*scale)))
            d.line([a,b],fill="#b7cbd2",width=max(3,int(5*scale)))

    def bridge(cx, ww, hh):
        """One large two-tone superstructure, with a broad dark window band."""
        block(cx,cy,ww,hh,"#dde7e6")
        d.rounded_rectangle((cx-ww*.22,cy-hh*.36,cx+ww*.31,cy+hh*.36),
                            radius=5,fill="#375360",outline="#f0f4ef",width=4)

    def funnel(cx, r):
        """Draw prominent oval exhaust caps for a cruiser/destroyer profile."""
        d.ellipse((cx-r,cy-r,cx+r,cy+r),fill="#273d47",
                  outline="#cde1df",width=5)
        d.ellipse((cx-r*.47,cy-r*.47,cx+r*.47,cy+r*.47),fill="#122b37")

    if name == "carrier":
        # Separate long flight deck and offset island; stylized aircraft shapes,
        # not copied from any real model.
        d.rounded_rectangle((left+18,cy-body+5,right-68,cy+body-5),radius=10,
                            fill="#485e69",outline="#9db4b9",width=3)
        d.line([(left+44,cy-10),(right-74,cy-10)],fill="#e3ded0",width=2)
        d.line([(left+44,cy+13),(right-74,cy+13)],fill="#d2c59a",width=2)
        for x in range(left+50,right-80,37):
            d.line([(x,cy),(x+17,cy)],fill="#d9e5e5",width=3)
        block(w*.60,cy-body+13,68,23)
        block(w*.61,cy-body+13,36,17,"#d0dce1")
        for x in [w*.17,w*.29,w*.42,w*.78]:
            yy=cy+29
            d.polygon([(x-15,yy),(x-5,yy-3),(x,yy-10),(x+5,yy-10),
                       (x+3,yy-2),(x+16,yy),(x+3,yy+3),(x+5,yy+10),
                       (x,yy+10),(x-5,yy+3)],fill="#bcd0d2",outline="#203e4a")
        for x in [left+36,right-89]:
            d.line([(x,cy-7),(x,cy+9)], fill="#eadcb8", width=3)
    elif name == "submarine":
        # A rounded hull, contrasting central sail and clearly visible stern
        # planes distinguish this identity from the similarly long cruiser.
        d.rounded_rectangle((left+36,cy-31,right-38,cy+31), radius=29,
                            fill="#385464",outline="#9dc0cb",width=5)
        block(w*.54,cy,110,48,"#b0c8cb")
        d.rounded_rectangle((w*.54-31,cy-13,w*.54+31,cy+13),
                            radius=7,fill="#254351",outline="#e2edeb",width=4)
        d.line([(left+42,cy-34),(left+42,cy+34)],fill="#d7e5e3",width=12)
        d.line([(right-49,cy-21),(right-49,cy+21)],fill="#a7c6d0",width=8)
    elif name == "battleship":
        # Four conspicuous circular main-gun mounts and a broad bridge.
        for cx,direction in [(w*.14,-1),(w*.29,-1),(w*.71,1),(w*.85,1)]:
            turret(cx,1.0,direction,3)
        bridge(w*.50,104,87)
    elif name == "cruiser":
        # Two guns and two dark exhaust funnels make its profile unique.
        turret(w*.19,.93,-1)
        turret(w*.81,.93)
        funnel(w*.39,23)
        funnel(w*.52,23)
        bridge(w*.66,60,62)
    elif name == "destroyer":
        # One forward gun, a strong bridge and prominent aft tube group.
        turret(w*.74,.82)
        bridge(w*.53,52,64)
        funnel(w*.36,19)
        for yy in (cy-17,cy,cy+17):
            d.rounded_rectangle((w*.13-7,yy-5,w*.25+7,yy+5),radius=4,
                                fill="#263f4c",outline="#dbe5e2",width=3)
    im.save(GRAPHICS/"ships"/f"{name}.png")


def effect(name):
    """Generate a transparent, softly feathered radial impact sprite."""
    n=320
    y,x=np.mgrid[0:n,0:n]; x=(x-n/2)/(n/2); y=(y-n/2)/(n/2)
    radius=np.sqrt(x*x+y*y); angle=np.arctan2(y,x)
    jagged=radius/(.83+.10*np.sin(7*angle)+.07*np.cos(11*angle))
    if name=="impact":
        alpha=np.clip(1-jagged,0,1)**.65
        inner=np.exp(-radius**2*8)
        red=np.full_like(radius,255); green=80+175*inner; blue=18+210*inner
    elif name=="splash":
        alpha=np.clip(1-radius,0,1)**1.7*(.55+.45*np.cos(12*angle+radius*7)**2)
        red=np.full_like(radius,212); green=np.full_like(radius,240); blue=np.full_like(radius,255)
    else:
        alpha=np.clip(1-radius,0,1)**1.8*(.78+.22*np.sin(18*x+10*y))
        red=np.full_like(radius,95); green=np.full_like(radius,108); blue=np.full_like(radius,116)
    im=np.dstack([red,green,blue,alpha*255]).clip(0,255).astype("uint8")
    Image.fromarray(im).save(GRAPHICS/"effects"/f"{name}.png")


def noise(t, low=0, high=18000):
    """Band-limit independently generated noise using the real FFT."""
    a=RNG.standard_normal(len(t)); freqs=np.fft.rfftfreq(len(t),1/RATE)
    spec=np.fft.rfft(a)
    lo=(freqs/np.maximum(freqs+low,1))**2 if low else 1
    hi=1/(1+(freqs/high)**4)
    result=np.fft.irfft(spec*lo*hi,len(t))
    return result / max(.00001,np.max(np.abs(result)))


def time(seconds):
    return np.arange(round(seconds*RATE))/RATE


def tone(t,freq,decay=5):
    return np.sin(2*np.pi*freq*t)*np.exp(-decay*t)


def write_wav(name,data,gain=.50,loop=False):
    """Write standard signed little-endian, 16-bit mono PCM."""
    data=np.array(data,dtype=float)
    if not loop:
        fade=min(len(data)//3, int(.015*RATE))
        data[:fade]*=np.linspace(0,1,fade)
        data[-fade:]*=np.linspace(1,0,fade)
    data*=gain/max(.00001,np.max(np.abs(data)))
    with wave.open(str(SOUNDS/f"{name}.wav"),"wb") as out:
        out.setnchannels(1);out.setsampwidth(2);out.setframerate(RATE)
        out.writeframes(np.int16(np.clip(data,-1,1)*32767).astype("<i2").tobytes())


def chime(name, notes, seconds=.75):
    """Synthesize an original three-tone cue, with short soft note envelopes."""
    t=time(seconds); data=np.zeros_like(t)
    for i,freq in enumerate(notes):
        step=round(i*.17*RATE); tt=t[:len(t)-step]
        env=(1-np.exp(-tt*45))*np.exp(-tt*5.5)
        data[step:]+=env*(np.sin(2*np.pi*freq*tt)+.22*np.sin(4*np.pi*freq*tt))
    write_wav(name,data,.45)


def sounds():
    t=time(.5);write_wav("cannon", .72*noise(t,20,2500)*np.exp(-t*19)
                         +.38*tone(t,72,10),.60)
    t=time(.62);write_wav("splash", noise(t,450,6300)*(1-np.exp(-t*36))*np.exp(-t*8)
                          +.12*tone(t,180,16),.46)
    t=time(.76);write_wav("explosion", .68*noise(t,15,1700)*np.exp(-t*7)
                          +.39*tone(t,54,5),.60)
    t=time(.95);write_wav("sinking", .53*noise(t,12,790)*np.exp(-t*3.5)
                          +.36*tone(t,48,3)+.18*tone(t,83,4),.57)
    t=time(.43);write_wav("sonar",tone(t,980,9)+.15*tone(t,1960,14),.32)
    t=time(.16);write_wav("placement",tone(t,650,24)+.18*tone(t,1100,38),.34)
    t=time(.20);write_wav("invalid",tone(t,185,18)+.35*tone(t,230,15),.30)
    chime("victory",[392,523.25,659.25],1.10)
    chime("defeat",[392,311.13,220],1.0)
    # The FFT noise is periodic; smoothly varying periodic envelopes make
    # the ambient loop's wrap continuous, without a hard repetitive beat.
    t=time(8); ambience=noise(t,35,900)*(.66+.20*np.cos(2*np.pi*t/4)+.11*np.sin(2*np.pi*t/8))
    write_wav("ocean",ambience,.32,loop=True)


if __name__=="__main__":
    for directory in (GRAPHICS/"ships",GRAPHICS/"effects",SOUNDS):
        directory.mkdir(parents=True,exist_ok=True)
    ocean()
    for name,length in [("carrier",5),("battleship",4),("cruiser",3),("submarine",3),("destroyer",2)]:
        ship(name,length)
    for name in ("impact","splash","smoke"): effect(name)
    sounds()
    print("Generated original ocean, five ship sprites, three effects and ten WAV files.")

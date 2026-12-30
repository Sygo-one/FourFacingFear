src=open('snd10.py').read(); i=src.index("d=4.25; t="); exec(src[:i])
# steady idle that is never quite the same: the game changes the pitch and the volume
d=11.4; r11=np.random.default_rng(77); n=int(d*SR); k=int(d*9)
rpm=np.interp(T(d),np.linspace(0,d,k),34+np.cumsum(r11.normal(0,2.2,k))*.35+r11.normal(0,2.6,k)); x=engine(np.clip(rpm,24,46),.08,171)
miss=np.interp(T(d),np.linspace(0,d,k*2),np.where(r11.random(k*2)<.13,.25,1)*r11.uniform(.75,1.05,k*2)); x=fl(x*miss,40,2600,2); save('S_SawLoop',loop(x,.4),.6)

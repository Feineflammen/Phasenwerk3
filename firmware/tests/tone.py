import numpy as np,sys
for f in sys.argv[1:]:
 a=np.fromfile(f,dtype='<i2').astype(float).reshape(3,44100)
 print(f)
 for vol,row in zip([26,60,100],a):
  z=np.abs(np.fft.rfft(row))
  assert z.argmax()==440
  thd=np.linalg.norm(z[880:4401:440])/z[440]*100
  print(f'volume={vol}, peak={int(max(abs(row)))}, THD (H2-H10)={thd:.4f}%')

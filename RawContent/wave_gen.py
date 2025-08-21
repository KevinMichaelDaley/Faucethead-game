import wave
import numpy as np
import sys
import glob
import os
# Open a wave file
filenames=[]
B=np.array([],dtype=np.float32)
for filename in sorted(glob.glob(sys.argv[1])):
    wav_file=wave.open(filename, 'rb')
    # Get parameters
    n_channels = wav_file.getnchannels()
    sample_width = wav_file.getsampwidth()
    framerate = wav_file.getframerate()
    n_frames = wav_file.getnframes()
    audio_data = wav_file.readframes(n_frames)
    duration = n_frames / framerate
    if duration>2.0:
        continue
    else:
        A=np.frombuffer(audio_data, dtype=np.int16)
        A=A/32768.0
        A=A.reshape(-1,n_channels)
        B=np.concatenate((B,A[:,0]),axis=0)
        B=np.concatenate((B,np.zeros(44100*2-len(A))),axis=0)
    filenames.append(filename)
    wav_file.close()
B=B.flatten()
print("const char* filenames[] = {",end="",file=sys.stdout)
for filename in filenames:
    print(f'    "{filename}",',file=sys.stdout)
print("};",file=sys.stdout)
print(f"int filenames_length={len(filenames)};",file=sys.stdout)
print("float bank[] = {",file=sys.stdout)
for i in range(len(B)):
    print(f"{B[i]:.6f},",file=sys.stdout)    
print("};",file=sys.stdout)
print(f"int bank_length={len(B)};",file=sys.stdout)


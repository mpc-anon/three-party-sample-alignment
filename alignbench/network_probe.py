"""Measure loopback ICMP RTT without an external ping dependency."""
import socket,struct,time,json,statistics,os
def checksum(data):
    if len(data)%2:data+=b'\0'
    total=sum(struct.unpack('!%dH'%(len(data)//2),data));total=(total&65535)+(total>>16);total=(total&65535)+(total>>16)
    return (~total)&65535
def main():
    ident=os.getpid()&65535;s=socket.socket(socket.AF_INET,socket.SOCK_RAW,socket.IPPROTO_ICMP);s.settimeout(5);values=[]
    try:
        for sequence in range(5):
            payload=b'align-network-check'+struct.pack('!H',sequence)
            header=struct.pack('!BBHHH',8,0,0,ident,sequence);packet=struct.pack('!BBHHH',8,0,checksum(header+payload),ident,sequence)+payload
            start=time.perf_counter();s.sendto(packet,('127.0.0.1',0))
            while True:
                msg,_=s.recvfrom(4096);offset=(msg[0]&15)*4;typ,code,check,pid,seq=struct.unpack('!BBHHH',msg[offset:offset+8])
                if typ==0 and pid==ident and seq==sequence:values.append(1000*(time.perf_counter()-start));break
            time.sleep(.05)
    finally:s.close()
    print(json.dumps({'target':'127.0.0.1','rtt_ms':values,'mean_rtt_ms':statistics.mean(values),'median_rtt_ms':statistics.median(values)},indent=2))
if __name__=='__main__':main()

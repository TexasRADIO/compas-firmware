"""Lossless packing for the 727 recordings, shared by the real and stand-in banks.

Decoded by fill727() in board/board.c. Each clip is a byte-aligned bit stream,
most significant bit first, in groups of 32 samples (the last one padded):

    1 bit   order: 0 predicts the previous sample, 1 also repeats its slope
    4 bits  k, the Rice parameter
    32 x    the prediction error, folded to unsigned (0,-1,1,-2...): u>>k zeros,
            a one, then the low k bits of u

An error whose u>>k is 16-k or more is written as 16-k zeros and u in 16 bits,
so an ordinary code is at most 16 bits, which one refill always provides.
"""
GROUP=32

def _errors(samples):
    first=[];second=[];previous=slope=0
    for value in samples:
        delta=value-previous
        first.append(delta);second.append(delta-slope)
        previous=value;slope=delta
    return first,second

def _fold(error):
    if not -32768<=error<=32767:raise ValueError("727 prediction error outside 16 bits")
    return 2*error if error>=0 else -2*error-1

def _bits(folded,k):
    limit=16-k
    return sum((u>>k)+1+k if u>>k<limit else limit+16 for u in folded)

def pack(samples):
    """Return the packed clip as bytes."""
    orders=_errors(samples)
    stream=0;length=0;out=bytearray()
    def put(value,bits):
        nonlocal stream,length
        stream=stream<<bits|value;length+=bits
        while length>=8:
            length-=8;out.append(stream>>length);stream&=(1<<length)-1
    for start in range(0,len(samples),GROUP):
        choices=[]
        for order,errors in enumerate(orders):
            folded=[_fold(e) for e in errors[start:start+GROUP]]
            folded+=[0]*(GROUP-len(folded))
            choices+=[(_bits(folded,k),order,k,folded) for k in range(16)]
        _,order,k,folded=min(choices)
        put(order<<4|k,5)
        for u in folded:
            if u>>k<16-k:put(1<<k|u&((1<<k)-1),(u>>k)+1+k)
            else:put(u,16-k+16)
    if length:put(0,8-length)
    return bytes(out)

def unpack(data,count):
    """Reference decoder, used to prove every bank before it is written."""
    position=0
    def take(n):
        nonlocal position
        first=position>>3;last=(position+n+7)>>3
        value=int.from_bytes(data[first:last],"big")>>(last*8-position-n)&((1<<n)-1)
        position+=n
        return value
    out=[];sample=delta=0
    while len(out)<count:
        order=take(1);k=take(4)
        for _ in range(GROUP):
            zeros=0
            while zeros<16-k and not take(1):zeros+=1
            u=zeros<<k|take(k) if zeros<16-k else take(16)
            error=-(u>>1)-1 if u&1 else u>>1
            delta=(delta if order else 0)+error;sample+=delta
            out.append(sample)
    return out[:count]

def pack_bank(clips):
    """Pack clips in order: (bank bytes, [offset of each clip])."""
    bank=bytearray();offsets=[]
    for samples in clips:
        packed=pack(samples)
        if unpack(packed,len(samples))!=list(samples):raise ValueError("727 packing is not lossless")
        offsets.append(len(bank));bank+=packed
    bank+=bytes(3) # the decoder reads up to three bytes past its last code
    return bytes(bank),offsets

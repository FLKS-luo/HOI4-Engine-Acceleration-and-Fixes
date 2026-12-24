        hq126_skip[0]=reinterpret_cast<void*>(image+0x35c384);
        if(match(0x35bf4c,"\x41\x8b\x45\x08\x85\xc0\x0f\x85\x03\x03\x00\x00\x49\x8b",14)&&match(0x35c384,"\x48\x8b\x44\x24\x38\x48\x8b\x4c\x24\x30\x48\x83\xc1\x08",14)&&
           hook("HQ126Damage",0x35bf4c,6,reinterpret_cast<void*>(&HQ126Damage),&hq126_original[0]))mask|=1;
        hq126_skip[2]=reinterpret_cast<void*>(image+0x381739);
        if(match(0x3816b9,"\x48\x8d\x8d\xf8\x01\x00\x00\xe8\x6b\x9d\x88\x00\x48\x89",14)&&
           match(0x38171a,"\x48\x89\x5c\x24\x28\x48\x89\x74\x24\x20\x4d\x8b\xce\x4c\x8b\xc7",16)&&
           match(0x381739,"\x49\x8b\xd5\x49\x8b\xcf\xe8\x3c\x54\x20\x00\x48\x8b\x1d",14)&&
           hook("HQ126Units",0x3816b9,7,reinterpret_cast<void*>(&HQ126Units),&hq126_original[2]))mask|=4;

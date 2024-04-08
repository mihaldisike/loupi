 
scp -C /lib64/libasan.so.8  root@felics.club:/srv/lib660
scp -C /lib64/libmaxminddb.so.0  root@felics.club:/srv/lib660
scp -C /lib64/libfmt.so.10  root@felics.club:/srv/lib660


scp -C /opt/Qt/6.6.1/gcc_64/lib/libQt6Network.so.6  root@felics.club:/srv/lib660
scp -C /opt/Qt/6.6.1/gcc_64/lib/libQt6Core.so.6  root@felics.club:/srv/lib660
scp -C /opt/Qt/6.6.1/gcc_64/lib/libQt6WebSockets.so.6  root@felics.club:/srv/lib660
scp -C /opt/Qt/6.6.1/gcc_64/lib/libicui18n.so.56  root@felics.club:/srv/lib660
scp -C /opt/Qt/6.6.1/gcc_64/lib/libicuuc.so.56  root@felics.club:/srv/lib660
scp -C /opt/Qt/6.6.1/gcc_64/lib/libicudata.so.56  root@felics.club:/srv/lib660

#opensuse stock uses another , older ssl lib, installing the new one system wise will brick nginx
scp -C /lib64/glibc-hwcaps/x86-64-v3/libssl.so.3.1.4  root@felics.club:/srv/lib660
scp -C /lib64/glibc-hwcaps/x86-64-v3/libcrypto.so.3.1.4  root@felics.club:/srv/lib660



zypper in libgthread-2_0-0 

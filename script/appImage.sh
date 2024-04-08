#download https://github.com/linuxdeploy/linuxdeploy/releases
#and also
#https://github.com/linuxdeploy/linuxdeploy-plugin-qt/releases
#do chmod +x ecc

NO_STRIP=1 QMAKE=/opt/Qt/6.6.1/gcc_64/bin/qmake /home/roy/Descargas/linuxdeploy-static-x86_64.AppImage --appdir AppDir --executable diter --plugin qt 

#copy ONCE the full directory
scp -Cr AppDir root@felics.club:/srv/diterV2/

#and than progressive increment with
rm AppDir/usr/bin/diter


NO_STRIP=1 QMAKE=/opt/Qt/6.6.1/gcc_64/bin/qmake /home/roy/Descargas/linuxdeploy-static-x86_64.AppImage --appdir AppDir --executable diter --plugin qt 

scp -C AppDir/usr/bin/diter  root@felics.club:/srv/diterV2/AppDir/usr/bin/diter

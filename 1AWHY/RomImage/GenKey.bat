if exist ..\..\AmiCrbKeys\ami_crb_priv_key.pem (
    copy ..\..\AmiCrbKeys\ami_crb_priv_key.pem .
)

if exist ..\..\AmiCrbKeys\ami_crb_pub_key.pem (
    copy ..\..\AmiCrbKeys\ami_crb_pub_key.pem .
)

copy .\MeuXmlFiles\meu_config.xml
copy .\MeuXmlFiles\OEMKeyManifest.xml

meu.exe -keyhash ami_crb_pub_key -key ami_crb_pub_key.pem


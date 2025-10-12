import os
import re
import sys
import argparse

def get_args ():
    example_text = '''
example:
  ChangeDataToXml -f [XmlFile] -h [NewHashFile]
  ChangeDataToXml -f [XmlFile] -h [NewHashFile] -p [ProfileNumber]
  ChangeDataToXml -f [XmlFile] -h [NewHashFile] -p [ProfileNumber] -t [TxtSupportedValue]
  ChangeDataToXml -f [XmlFile] -h [NewHashFile] -p [ProfileNumber] -t [TxtSupportedValue] --ptt [PttPwrUpStateValue]
'''
    argparser = argparse.ArgumentParser(description="Change data to xml file", add_help=False, epilog=example_text, formatter_class=argparse.RawDescriptionHelpFormatter)
    argparser.add_argument("-?", "--help",
                           dest="HelpString",
                           action="store_true",
                           help="Show ChangeDataToXml Help",
                           default=False
                           )
    argparser.add_argument("-f", "-F", "--file", "--File",
                           dest="XmlFile",
                           type=str,
                           help="A ME xml file.",
                           required=False
                           )
    argparser.add_argument("-h", "-H", "--hash", "--Hash",
                           dest="NewHashFile",
                           type=str,
                           help="A .txt file included hash value is used to udpate Hash in Xml file.",
                           required=False
                           )
    argparser.add_argument("-p", "-P", "--profile", "--Profile",
                           dest="ProfileNumber",
                           type=str,
                           help="Boot Guard Profile => (0, 3, 4 or 5)",
                           required=False
                           )
    argparser.add_argument("-t", "-T", "--txt", "--Txt",
                           dest="TxtSupportedValue",
                           type=str,
                           help="Txt Support Setting => (Yes or No)",
                           required=False
                           )
    argparser.add_argument("--ptt", "--PTT",
                           dest="PttPwrUpStateValue",
                           type=str,
                           help="PttPwrUpState Setting => (Enabled or Disabled)",
                           required=False
                           )
    argparser.add_argument("-r", "-R", "--redundancy", "--Redundancy",
                           dest="IfwiRedundancyValue",
                           type=str,
                           help="IfwiRedundancyEnabled Setting => (true or false)",
                           required=False
                           )
    argparser.add_argument("--fwid", "--FWID",
                           dest="FwUpdateOemId",
                           type=str,
                           help="FwUpdateOemId value => {0, 0, 0, {0, 0, 0, 0, 0, 0, 0, 0}}",
                           required=False
                           )
    args = argparser.parse_args()
    argv_len = len(sys.argv)
    # Show Help strig
    if argv_len <= 1 or args.HelpString==True:
        argparser.print_help()
        return args
    # Check Xml file is exist or not
    if not os.path.exists(args.XmlFile):
        print("Input Xml file is not exist!")

    return args

def ReadFileContent (file):
    if sys.version_info.major < 3:
        OpenFile = open(file, "r+")
    else:
        OpenFile = open(file, "r+", encoding='UTF-8')
    fileContent = OpenFile.read()
    OpenFile.close()
    return fileContent

def WriteFileContent (file,fileContent):
    if sys.version_info.major < 3:
        WriteFile = open(file, "w")
    else:
        WriteFile = open(file, "w", encoding='UTF-8')
    WriteFile.write(fileContent)
    WriteFile.close()
    return

def UpdateHashToXml (args):
    # Open Hash data
    HashFileContent = ReadFileContent (args.NewHashFile)

    # Update Hash data in xml file
    print("Update OemPublicKeyHash value '{}' in Xml file".format(HashFileContent))
    Keyword = '<OemPublicKeyHash value="'
    ReplaceNewHash = Keyword + HashFileContent + '"'
    XmlFileContent = ReadFileContent (args.XmlFile)
    OemHashPosition = XmlFileContent.find(Keyword)
    RegularEpx = "<OemPublicKeyHash value=\"[A-F0-9\s]{" + str(len(HashFileContent)) + "}\""
    if OemHashPosition >= 0:
        pattern = re.compile(RegularEpx,re.I)
        result = pattern.findall(XmlFileContent)
        XmlFileContent = XmlFileContent.replace(result[0], ReplaceNewHash)
        WriteFileContent (args.XmlFile,XmlFileContent)
    else:
        print ("OemPublicKeyHash value is not found in xml file, please check platform support or not.")

    return

def UpdateBootGuardProfile (args):
    if args.ProfileNumber == "0xFF":
        print ("Boot_Guard_Profile_Number is 0xFF, don't any update")
        return

    # Update BootGuardProfile in xml file
    ProfileValue = int(args.ProfileNumber, 0)
    print ("Update Boot Guard Profile '{}' in xml file".format(ProfileValue))
    ProfileKey = str(ProfileValue)
    Keyword = '<BtGuardProfileConfig value="'
    BGProfile_Dict = {"0": "Boot Guard Profile 0 - No_FVME", "3": "Boot Guard Profile 3 - VM", "4": "Boot Guard Profile 4 - FVE", "5": "Boot Guard Profile 5 - FVME"}
    BGProfileIsFound = 0
    ReplaceNewSetting = ""
    for BGkey, BGValue in BGProfile_Dict.items():
        if ProfileKey in BGkey:
            ReplaceNewSetting = Keyword + BGValue + '"'

    if ReplaceNewSetting == "":
        print ("Boot Guard Profile is incorrect.")
        return

    XmlFileContent = ReadFileContent (args.XmlFile)
    for BGkey, BGValue in BGProfile_Dict.items():
        FullKeyword = Keyword + BGValue + '"'
        BGProfilePosition = XmlFileContent.find(FullKeyword)
        if BGProfilePosition >= 0:
            BGProfileIsFound += 1
            pattern = re.compile(FullKeyword,re.I)
            result = pattern.findall(XmlFileContent)
            XmlFileContent = XmlFileContent.replace(result[0], ReplaceNewSetting)
            WriteFileContent (args.XmlFile,XmlFileContent)

    if BGProfileIsFound == 0:
        print ("Boot Guard Profile is not found in xml file, please check platform support or not.")

    return

def UpdateTxtSupported (args):
    if args.TxtSupportedValue == "0xFF":
        print ("Txt_Supported_Setting is 0xFF, don't any update")
        return

    # Update TxtSupported in xml file
    print ("Update TxtSupported value '{}' in xml file".format(args.TxtSupportedValue))
    Keyword = '<TxtSupported value="'
    TxtSupported_List = ["Yes","No"]
    ReplaceNewSetting = ""
    for CheckTxtValue in TxtSupported_List:
        if args.TxtSupportedValue in CheckTxtValue:
            ReplaceNewSetting = Keyword + args.TxtSupportedValue + '"'

    if ReplaceNewSetting == "":
        print ("TxtSupported value is incorrect.")
        return

    XmlFileContent = ReadFileContent (args.XmlFile)
    TxtSupportedPosition = XmlFileContent.find(Keyword)
    RegularEpx = "<TxtSupported value=\"\S+\""
    if TxtSupportedPosition >= 0:
        pattern = re.compile(RegularEpx,re.I)
        result = pattern.findall(XmlFileContent)
        XmlFileContent = XmlFileContent.replace(result[0], ReplaceNewSetting)
        WriteFileContent (args.XmlFile,XmlFileContent)
    else:
        print ("TxtSupported value is not found in xml file, please check platform support or not.")

    return

def UpdatePttPwrUpState (args):
    if args.PttPwrUpStateValue == "0xFF":
        print ("PttPwrUpState_Setting is 0xFF, don't any update")
        return

    # Update PttPwrUpState in Xml file
    print ("Update PttPwrUpState value '{}' in xml file".format(args.PttPwrUpStateValue))
    Keyword = '<PttPwrUpState value="'
    PttPwrUpState_List = ["Enabled","Disabled"]
    ReplaceNewSetting = ""
    for CheckPttValue in PttPwrUpState_List:
        if args.PttPwrUpStateValue  in CheckPttValue:
            ReplaceNewSetting = Keyword + args.PttPwrUpStateValue + '"'

    if ReplaceNewSetting == "":
        print ("PttPwrUpStateValue value is incorrect.")
        return

    XmlFileContent = ReadFileContent (args.XmlFile)
    PttPwrUpStatePosition = XmlFileContent.find(Keyword)
    RegularEpx = "<PttPwrUpState value=\"\S+\""
    if PttPwrUpStatePosition >= 0:
        pattern = re.compile(RegularEpx,re.I)
        result = pattern.findall(XmlFileContent)
        XmlFileContent = XmlFileContent.replace(result[0], ReplaceNewSetting)
        WriteFileContent (args.XmlFile,XmlFileContent)
    else:
        print ("PttPwrUpState value is not found in xml file, please check platform support or not.")

    return

def UpdateIfwiRedundancy (args):
    if args.IfwiRedundancyValue == "0xFF":
        print ("IfwiRedundancyEnabled_Setting is 0xFF, don't any update")
        return

    # Update IfwiRedundancyEnabled in Xml file
    print ("Update IfwiRedundancyEnabled value '{}' in xml file".format(args.IfwiRedundancyValue))
    Keyword = '<IfwiRedundancyEnabled value="'
    IfwiRedundancyEnabled_List = ["true","false"]
    ReplaceNewSetting = ""
    for CheckIfwiRedundancy in IfwiRedundancyEnabled_List:
        if args.IfwiRedundancyValue  in CheckIfwiRedundancy:
            ReplaceNewSetting = Keyword + args.IfwiRedundancyValue + '"'

    if ReplaceNewSetting == "":
        print ("IfwiRedundancyEnabled value is incorrect.")
        return

    XmlFileContent = ReadFileContent (args.XmlFile)
    IfwiRedundancyPosition = XmlFileContent.find(Keyword)
    RegularEpx = "<IfwiRedundancyEnabled value=\"\S+\""
    if IfwiRedundancyPosition >= 0:
        pattern = re.compile(RegularEpx,re.I)
        result = pattern.findall(XmlFileContent)
        XmlFileContent = XmlFileContent.replace(result[0], ReplaceNewSetting)
        WriteFileContent (args.XmlFile,XmlFileContent)
    else:
        print ("IfwiRedundancyEnabled value is not found in xml file, please check platform support or not.")

    return

def UpdateFwUpdateOemId (args):
    if args.FwUpdateOemId == '{0, 0, 0, {0, 0, 0, 0, 0, 0, 0, 0}}':
        print ("ME_FW_OEM_ID is {0, 0, 0, {0, 0, 0, 0, 0, 0, 0, 0}}, don't any update")
        return

    # Change UUID format to GUID format
    print ("Update FwUpdateOemId value '{}' in Xml file".format(args.FwUpdateOemId))
    FwUpdateOemIdValue = args.FwUpdateOemId.replace(" ","")
    FwUpdateOemIdValue = FwUpdateOemIdValue.replace("{","")
    FwUpdateOemIdValue = FwUpdateOemIdValue.replace("}","")
    FwUpdateOemIdValue = FwUpdateOemIdValue.replace(",","")
    FwUpdateOemIdValue = FwUpdateOemIdValue.replace("0x","")

    if (len(FwUpdateOemIdValue) < 32) or (len(FwUpdateOemIdValue) > 32):
      print ("FwUpdateOemId Value is incorrect. It should contains only 32 hex digits.")
      return

    FwUpdateOemIdValue = FwUpdateOemIdValue[:20] + '-' + FwUpdateOemIdValue[20:]
    FwUpdateOemIdValue = FwUpdateOemIdValue[:16] + '-' + FwUpdateOemIdValue[16:]
    FwUpdateOemIdValue = FwUpdateOemIdValue[:12] + '-' + FwUpdateOemIdValue[12:]
    FwUpdateOemIdValue = FwUpdateOemIdValue[:8] + '-' + FwUpdateOemIdValue[8:]
    print ("Change UUID format to GUID format '{}'".format(FwUpdateOemIdValue))

    Keyword = '<FwUpdateOemId value="'
    ReplaceNewHash = Keyword + FwUpdateOemIdValue + '"'
    # Update FW Update OEM ID in xml file
    XmlFileContent = ReadFileContent (args.XmlFile)
    OemIdPosition = XmlFileContent.find(Keyword)
    RegularEpx = "<FwUpdateOemId value=\"[0-9a-fA-F]{8}\-[0-9a-fA-F]{4}\-[0-9a-fA-F]{4}\-[0-9a-fA-F]{4}\-[0-9a-fA-F]{12}\""
    if OemIdPosition >= 0:
        pattern = re.compile(RegularEpx,re.I)
        result = pattern.findall(XmlFileContent)
        XmlFileContent = XmlFileContent.replace(result[0], ReplaceNewHash)
        WriteFileContent (args.XmlFile,XmlFileContent)
    else:
        print ("FwUpdateOemId value is not found in xml file, please check platform support or not.")

    return

def Main ():
    # Parse the options and args
    args = get_args ()

    # Excute ChangeDataToXml command option
    if args.XmlFile != None:
        print ("Change Data to '{}' file".format(args.XmlFile))
    if args.NewHashFile:
        UpdateHashToXml (args)
    if args.ProfileNumber:
        UpdateBootGuardProfile (args)
    if args.TxtSupportedValue:
        UpdateTxtSupported (args)
    if args.PttPwrUpStateValue:
        UpdatePttPwrUpState (args)
    if args.IfwiRedundancyValue:
        UpdateIfwiRedundancy (args)
    if args.FwUpdateOemId:
        UpdateFwUpdateOemId (args)

    return 0

if __name__ == '__main__':
    Main ()
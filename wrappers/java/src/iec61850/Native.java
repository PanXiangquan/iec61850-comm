package iec61850;

/* Java 调用层，使用 JDK 17 的 incubator foreign。
   Windows 加载 dll，Linux（含麒麟、统信 UOS、openEuler）加载 so，macOS 加载 dylib。
   这套声明不区分 x86 和 ARM，由 JDK 按本机 ABI 调用。 */

import jdk.incubator.foreign.CLinker;
import jdk.incubator.foreign.FunctionDescriptor;
import jdk.incubator.foreign.MemoryAccess;
import jdk.incubator.foreign.MemoryAddress;
import jdk.incubator.foreign.MemorySegment;
import jdk.incubator.foreign.ResourceScope;
import jdk.incubator.foreign.SymbolLookup;

import java.lang.invoke.MethodHandle;
import java.lang.invoke.MethodType;
import java.nio.file.Files;
import java.nio.file.Path;

final class Native {
    private static final MethodHandle version;
    private static final MethodHandle strerror;
    private static final MethodHandle modelCreate;
    private static final MethodHandle modelDestroy;
    private static final MethodHandle loadFile;
    private static final MethodHandle loadFileIed;
    private static final MethodHandle setStatus;
    private static final MethodHandle domainCount;
    private static final MethodHandle domainName;
    private static final MethodHandle lnCount;
    private static final MethodHandle lnAt;
    private static final MethodHandle datasetCount;
    private static final MethodHandle datasetItem;
    private static final MethodHandle datasetMemberCount;
    private static final MethodHandle datasetMemberAt;
    private static final MethodHandle datasetDynamic;
    private static final MethodHandle datasetCreate;
    private static final MethodHandle datasetDelete;
    private static final MethodHandle datasetModify;
    private static final MethodHandle datasetRead;
    private static final MethodHandle datasetWrite;
    private static final MethodHandle modelNames;
    private static final MethodHandle serverDir;
    private static final MethodHandle lnDir;
    private static final MethodHandle lnObjects;
    private static final MethodHandle datasetDir;
    private static final MethodHandle dataDir;
    private static final MethodHandle dataDef;
    private static final MethodHandle dataDefText;
    private static final MethodHandle dataRead;
    private static final MethodHandle dataWrite;
    private static final MethodHandle readAll;
    private static final MethodHandle allCb;
    private static final MethodHandle allCbValues;
    private static final MethodHandle controlCount;
    private static final MethodHandle controlRef;
    private static final MethodHandle controlSelected;
    private static final MethodHandle controlRemainMs;
    private static final MethodHandle controlTimed;
    private static final MethodHandle controlOperTm;
    private static final MethodHandle controlTimedRemainS;
    private static final MethodHandle controlModel;
    private static final MethodHandle nodeSubOn;
    private static final MethodHandle nodeSubQuality;
    private static final MethodHandle setUtf8;
    private static final MethodHandle getUtf8;
    private static final MethodHandle setBtime;
    private static final MethodHandle getBtime;
    private static final MethodHandle identify;
    private static final MethodHandle status;
    private static final MethodHandle dsRef;
    private static final MethodHandle dsElement;
    private static final MethodHandle gooseRef;
    private static final MethodHandle gooseElement;
    private static final MethodHandle svRef;
    private static final MethodHandle svElement;
    private static final MethodHandle logStatus;
    private static final MethodHandle find;
    private static final MethodHandle setBool;
    private static final MethodHandle getBool;
    private static final MethodHandle setFloat;
    private static final MethodHandle getFloat;
    private static final MethodHandle reportCount;
    private static final MethodHandle reportId;
    private static final MethodHandle reportItem;
    private static final MethodHandle reportDatset;
    private static final MethodHandle reportConfRev;
    private static final MethodHandle reportEnabled;
    private static final MethodHandle reportInfo;
    private static final MethodHandle reportSetOptflds;
    private static final MethodHandle reportSetTrgops;
    private static final MethodHandle reportSetBuftm;
    private static final MethodHandle reportSetIntgpd;
    private static final MethodHandle reportSetRptid;
    private static final MethodHandle reportSetDatset;
    private static final MethodHandle reportReserve;
    private static final MethodHandle reportReserved;
    private static final MethodHandle gooseCount;
    private static final MethodHandle gooseId;
    private static final MethodHandle gooseItem;
    private static final MethodHandle gooseDatset;
    private static final MethodHandle gooseConfRev;
    private static final MethodHandle gooseEnabled;
    private static final MethodHandle gooseStNum;
    private static final MethodHandle gooseSqNum;
    private static final MethodHandle gooseInfo;
    private static final MethodHandle gooseSetMinMs;
    private static final MethodHandle gooseSetMaxMs;
    private static final MethodHandle gooseSetId;
    private static final MethodHandle gooseSetDatset;
    private static final MethodHandle svCount;
    private static final MethodHandle svId;
    private static final MethodHandle svItem;
    private static final MethodHandle svDatset;
    private static final MethodHandle svConfRev;
    private static final MethodHandle svEnabled;
    private static final MethodHandle svSmpCnt;
    private static final MethodHandle svSmpRate;
    private static final MethodHandle svSmpMod;
    private static final MethodHandle svNoasdu;
    private static final MethodHandle svInfo;
    private static final MethodHandle svSetSmpRate;
    private static final MethodHandle svSetId;
    private static final MethodHandle svSetSmpMod;
    private static final MethodHandle svSetSmpSynch;
    private static final MethodHandle svSetDatset;
    private static final MethodHandle svReserve;
    private static final MethodHandle svReserved;
    private static final MethodHandle lcbCount;
    private static final MethodHandle lcbId;
    private static final MethodHandle lcbItem;
    private static final MethodHandle lcbDatset;
    private static final MethodHandle lcbEnabled;
    private static final MethodHandle lcbEnable;
    private static final MethodHandle lcbInfo;
    private static final MethodHandle lcbSetTrgops;
    private static final MethodHandle lcbSetIntgpd;
    private static final MethodHandle lcbSetBuftm;
    private static final MethodHandle lcbSetDatset;
    private static final MethodHandle lcbSetLogref;
    private static final MethodHandle lcbSetOptflds;
    private static final MethodHandle logWrite;
    private static final MethodHandle logCount;
    private static final MethodHandle logRead;
    private static final MethodHandle logAfter;
    private static final MethodHandle logByTime;
    private static final MethodHandle logClear;
    private static final MethodHandle logNames;
    private static final MethodHandle fileCount;
    private static final MethodHandle fileName;
    private static final MethodHandle fileDir;
    private static final MethodHandle fileAttr;
    private static final MethodHandle fileObtain;
    private static final MethodHandle setFileChunk;
    private static final MethodHandle fileChunk;
    private static final MethodHandle setObtainQueue;
    private static final MethodHandle obtainQueue;
    private static final MethodHandle sgcbInfo;
    private static final MethodHandle serverCreate;
    private static final MethodHandle serverDestroy;
    private static final MethodHandle serverListen;
    private static final MethodHandle serverPort;
    private static final MethodHandle serverPoll;
    private static final MethodHandle serverSetNonblock;
    private static final MethodHandle serverNonblock;
    private static final MethodHandle serverAbort;
    private static final MethodHandle serverStop;
    private static final MethodHandle serverRunning;
    private static final MethodHandle clientCreate;
    private static final MethodHandle clientDestroy;
    private static final MethodHandle clientConnect;
    private static final MethodHandle clientClose;
    private static final MethodHandle clientReadBool;
    private static final MethodHandle clientWriteBool;
    private static final MethodHandle clientReadFloat;
    private static final MethodHandle clientWriteFloat;
    private static final MethodHandle clientReadDouble;
    private static final MethodHandle clientWriteDouble;

    private static final MethodHandle setLogHook;
    private static final MethodHandle setLogLevel;
    private static final MethodHandle logLevel;
    private static final MethodHandle logLevelName;
    private static final MethodHandle commProfiles;
    private static final MethodHandle fcName;
    private static final MethodHandle kindName;
    private static final MethodHandle commReady;
    private static final MethodHandle timeNow;
    private static final MethodHandle timeFromUnix;
    private static final MethodHandle timeToUnix;
    private static final MethodHandle timeSetQuality;
    private static final MethodHandle timeAccuracy;
    private static final MethodHandle timeNotSync;
    private static final MethodHandle monoMs;
    private static final MethodHandle modelLoadMemory;
    private static final MethodHandle modelLoadMemoryIed;
    private static final MethodHandle sclIedNames;
    private static final MethodHandle sclApNames;
    private static final MethodHandle sclIedNamesFile;
    private static final MethodHandle sclApNamesFile;
    private static final MethodHandle modelLookupMms;
    private static final MethodHandle modelIedName;
    private static final MethodHandle modelApName;
    private static final MethodHandle modelIp;
    private static final MethodHandle modelIpSubnet;
    private static final MethodHandle modelIpGateway;
    private static final MethodHandle modelIpv6;
    private static final MethodHandle modelIpv6Subnet;
    private static final MethodHandle modelIpv6Gateway;
    private static final MethodHandle modelMmsPort;
    private static final MethodHandle modelServerTimeout;
    private static final MethodHandle modelAuth;
    private static final MethodHandle modelServices;
    private static final MethodHandle modelSetToRo;
    private static final MethodHandle modelAssocMax;
    private static final MethodHandle modelConfDsMax;
    private static final MethodHandle modelConfDsAttr;
    private static final MethodHandle modelDynDsMax;
    private static final MethodHandle modelDynDsAttr;
    private static final MethodHandle modelConfDsModify;
    private static final MethodHandle modelRptMax;
    private static final MethodHandle modelRptMaxBuf;
    private static final MethodHandle modelRptBufConf;
    private static final MethodHandle modelSvDeliveryConf;
    private static final MethodHandle modelSgConfResv;
    private static final MethodHandle modelCommIpv6;
    private static final MethodHandle modelFileFtp;
    private static final MethodHandle modelFileFtps;
    private static final MethodHandle modelClientServices;
    private static final MethodHandle modelClientMaxAttr;
    private static final MethodHandle modelClientMaxReports;
    private static final MethodHandle modelClientMaxGoose;
    private static final MethodHandle modelClientMaxSmv;
    private static final MethodHandle modelSubGooseMax;
    private static final MethodHandle modelSubSvMax;
    private static final MethodHandle modelSigrefMax;
    private static final MethodHandle modelRedProt;
    private static final MethodHandle modelTimeSync;
    private static final MethodHandle modelGooseKda;
    private static final MethodHandle modelSvKda;
    private static final MethodHandle modelLogMax;
    private static final MethodHandle modelGooseMax;
    private static final MethodHandle modelSvMax;
    private static final MethodHandle modelNameLength;
    private static final MethodHandle modelConfLnFixPrefix;
    private static final MethodHandle modelConfLnFixInst;
    private static final MethodHandle modelSvSamplesPerSec;
    private static final MethodHandle modelSvPdcTimestamp;
    private static final MethodHandle modelSvSynchSrcId;
    private static final MethodHandle modelSvRateCount;
    private static final MethodHandle modelSvRateAt;
    private static final MethodHandle modelCbSetting;
    private static final MethodHandle modelPhysconn;
    private static final MethodHandle reportClients;
    private static final MethodHandle gooseIedNames;
    private static final MethodHandle svIedNames;
    private static final MethodHandle svSubCount;
    private static final MethodHandle svSubAt;
    private static final MethodHandle modelSclEdition;
    private static final MethodHandle modelEdition;
    private static final MethodHandle modelEditionName;
    private static final MethodHandle modelSetEdition;
    private static final MethodHandle modelSetEditionName;
    private static final MethodHandle modelEditionHas;
    private static final MethodHandle modelSclNsVersion;
    private static final MethodHandle modelSclNsRevision;
    private static final MethodHandle modelSclNsRelease;
    private static final MethodHandle modelSclVersion;
    private static final MethodHandle modelSclRevision;
    private static final MethodHandle modelSclRelease;
    private static final MethodHandle modelHeaderId;
    private static final MethodHandle modelSetIdentify;
    private static final MethodHandle modelSetDataHook;
    private static final MethodHandle nodeName;
    private static final MethodHandle nodeKind;
    private static final MethodHandle nodeBitLen;
    private static final MethodHandle nodeVisMax;
    private static final MethodHandle nodeOctetMax;
    private static final MethodHandle nodeFc;
    private static final MethodHandle nodeChild;
    private static final MethodHandle nodeChildCount;
    private static final MethodHandle nodeChildAt;
    private static final MethodHandle nodeChildNamed;
    private static final MethodHandle nodeNext;
    private static final MethodHandle nodeParent;
    private static final MethodHandle nodeObjRef;
    private static final MethodHandle nodeMmsItem;
    private static final MethodHandle nodeSetInt;
    private static final MethodHandle nodeGetInt;
    private static final MethodHandle nodeSetInt64;
    private static final MethodHandle nodeGetInt64;
    private static final MethodHandle nodeSetInt128;
    private static final MethodHandle nodeGetInt128;
    private static final MethodHandle nodeSetUint;
    private static final MethodHandle nodeGetUint;
    private static final MethodHandle nodeSetUint64;
    private static final MethodHandle nodeGetUint64;
    private static final MethodHandle nodeSetUint128;
    private static final MethodHandle nodeGetUint128;
    private static final MethodHandle nodeSetDouble;
    private static final MethodHandle nodeGetDouble;
    private static final MethodHandle nodeSetBitstr;
    private static final MethodHandle nodeGetBitstr;
    private static final MethodHandle nodeSetBitstrBytes;
    private static final MethodHandle nodeGetBitstrBytes;
    private static final MethodHandle nodeSetVis;
    private static final MethodHandle nodeVis;
    private static final MethodHandle nodeSetOctet;
    private static final MethodHandle nodeGetOctet;
    private static final MethodHandle nodeSetUtc;
    private static final MethodHandle nodeGetUtc;
    private static final MethodHandle nodeSetQuality;
    private static final MethodHandle nodeGetQuality;
    private static final MethodHandle nodeSetQbit;
    private static final MethodHandle nodeSubstituteBool;
    private static final MethodHandle nodeSubstituteInt;
    private static final MethodHandle nodeSubstituteFloat;
    private static final MethodHandle nodeSubstituteVis;
    private static final MethodHandle nodeSubstituteUint;
    private static final MethodHandle nodeSubstituteUtc;
    private static final MethodHandle nodeSubstituteInt64;
    private static final MethodHandle nodeSubstituteInt128;
    private static final MethodHandle nodeSubstituteUint64;
    private static final MethodHandle nodeSubstituteUint128;
    private static final MethodHandle nodeSubstituteDouble;
    private static final MethodHandle nodeSubstituteOctet;
    private static final MethodHandle nodeSubstituteBitstr;
    private static final MethodHandle nodeSubstituteBitstrBytes;
    private static final MethodHandle nodeSubstituteUtf8;
    private static final MethodHandle nodeSaddr;
    private static final MethodHandle nodeTransient;
    private static final MethodHandle modelSetSim;
    private static final MethodHandle modelSim;
    private static final MethodHandle modelSimActive;
    private static final MethodHandle watchRefresh;
    private static final MethodHandle controlSetHandler;
    private static final MethodHandle controlSelect;
    private static final MethodHandle controlSelectValue;
    private static final MethodHandle controlOperate;
    private static final MethodHandle controlCancel;
    private static final MethodHandle controlCancelCmd;
    private static final MethodHandle controlTick;
    private static final MethodHandle trkLast;
    private static final MethodHandle modelLdBeh;
    private static final MethodHandle modelLdMod;
    private static final MethodHandle modelLdLoc;
    private static final MethodHandle modelLdHealth;
    private static final MethodHandle sgSelectActive;
    private static final MethodHandle sgSelectEdit;
    private static final MethodHandle sgSetBool;
    private static final MethodHandle sgSetInt;
    private static final MethodHandle sgSetFloat;
    private static final MethodHandle sgSetVis;
    private static final MethodHandle sgSetUint;
    private static final MethodHandle sgSetInt64;
    private static final MethodHandle sgSetUint64;
    private static final MethodHandle sgSetDouble;
    private static final MethodHandle sgSetUtf8;
    private static final MethodHandle sgSetUtc;
    private static final MethodHandle sgSetOctet;
    private static final MethodHandle sgSetInt128;
    private static final MethodHandle sgSetUint128;
    private static final MethodHandle sgSetBitstr;
    private static final MethodHandle sgSetBitstrBytes;
    private static final MethodHandle sgConfirm;
    private static final MethodHandle sgGetBool;
    private static final MethodHandle sgGetInt;
    private static final MethodHandle sgGetFloat;
    private static final MethodHandle sgGetVis;
    private static final MethodHandle sgGetUint;
    private static final MethodHandle sgGetInt64;
    private static final MethodHandle sgGetUint64;
    private static final MethodHandle sgGetDouble;
    private static final MethodHandle sgGetUtf8;
    private static final MethodHandle sgGetUtc;
    private static final MethodHandle sgGetOctet;
    private static final MethodHandle sgGetInt128;
    private static final MethodHandle sgGetUint128;
    private static final MethodHandle sgGetBitstr;
    private static final MethodHandle sgGetBitstrBytes;
    private static final MethodHandle sgActive;
    private static final MethodHandle sgEdit;
    private static final MethodHandle sgCount;
    private static final MethodHandle sgLastAct;
    private static final MethodHandle sgReserve;
    private static final MethodHandle sgResvTms;
    private static final MethodHandle sgResvOwner;
    private static final MethodHandle reportBuffered;
    private static final MethodHandle reportEnable;
    private static final MethodHandle reportClientCount;
    private static final MethodHandle reportClientAt;
    private static final MethodHandle reportSetResvExcl;
    private static final MethodHandle reportSetSegmentMax;
    private static final MethodHandle reportGi;
    private static final MethodHandle reportBufferedCount;
    private static final MethodHandle reportBufCap;
    private static final MethodHandle reportTick;
    private static final MethodHandle reportEncode;
    private static final MethodHandle reportEncodeMms;
    private static final MethodHandle reportHeadEntry;
    private static final MethodHandle reportSync;
    private static final MethodHandle reportPurge;
    private static final MethodHandle reportParse;
    private static final MethodHandle reportInclusion;
    private static final MethodHandle reportReason;
    private static final MethodHandle reportReasm;
    private static final MethodHandle gooseSetHook;
    private static final MethodHandle gooseTick;
    private static final MethodHandle gooseEnable;
    private static final MethodHandle gooseSubCount;
    private static final MethodHandle gooseSubAt;
    private static final MethodHandle gooseSetSec;
    private static final MethodHandle gooseSetSecNext;
    private static final MethodHandle gooseDecode;
    private static final MethodHandle gooseAlldata;
    private static final MethodHandle gooseApply;
    private static final MethodHandle gooseLive;
    private static final MethodHandle goosePhyaddr;
    private static final MethodHandle gooseSetPhyaddr;
    private static final MethodHandle svAlldata;
    private static final MethodHandle svSetHook;
    private static final MethodHandle svSet92le;
    private static final MethodHandle sv92lePack;
    private static final MethodHandle sv92leGet;
    private static final MethodHandle svPublish;
    private static final MethodHandle svSetSec;
    private static final MethodHandle svSetSecNext;
    private static final MethodHandle svEnable;
    private static final MethodHandle svPhyaddr;
    private static final MethodHandle svSetPhyaddr;
    private static final MethodHandle svDecode;
    private static final MethodHandle svDecodeN;
    private static final MethodHandle svSetNoasdu;
    private static final MethodHandle svSetOpt;
    private static final MethodHandle svSetGmid;
    private static final MethodHandle svGmid;
    private static final MethodHandle svCapture;
    private static final MethodHandle svSetQinq;
    private static final MethodHandle gooseSetQinq;
    private static final MethodHandle svQinq;
    private static final MethodHandle gooseQinq;
    private static final MethodHandle gooseSetFixed;
    private static final MethodHandle gooseFixed;
    private static final MethodHandle svSetFixed;
    private static final MethodHandle svFixed;
    private static final MethodHandle svApply;
    private static final MethodHandle svLive;
    private static final MethodHandle logVars;
    private static final MethodHandle fileAdd;
    private static final MethodHandle fileGet;
    private static final MethodHandle fileDelete;
    private static final MethodHandle fileRename;
    private static final MethodHandle runtimeTick;
    private static final MethodHandle serverConnCount;
    private static final MethodHandle serverSetMaxConn;
    private static final MethodHandle serverSetAssocHook;
    private static final MethodHandle serverSetKeepalive;
    private static final MethodHandle clientSetKeepalive;
    private static final MethodHandle serverSetTls;
    private static final MethodHandle serverSetTlsCa;
    private static final MethodHandle serverSetPassword;
    private static final MethodHandle serverSetAcseCert;
    private static final MethodHandle clientSetPassword;
    private static final MethodHandle clientSetOsi;
    private static final MethodHandle serverSetOsi;
    private static final MethodHandle tlsSupported;
    private static final MethodHandle clientSetEdition;
    private static final MethodHandle clientSetEditionName;
    private static final MethodHandle clientEdition;
    private static final MethodHandle clientEditionName;
    private static final MethodHandle clientEditionHas;
    private static final MethodHandle clientConnectTls;
    private static final MethodHandle clientSetTls;
    private static final MethodHandle clientSetAcseCert;
    private static final MethodHandle clientMaxPdu;
    private static final MethodHandle clientOutstanding;
    private static final MethodHandle clientLastInvoke;
    private static final MethodHandle clientPostRead;
    private static final MethodHandle clientPostWrite;
    private static final MethodHandle clientWaitMms;
    private static final MethodHandle clientSetNonblock;
    private static final MethodHandle clientNonblock;
    private static final MethodHandle clientPoll;
    private static final MethodHandle clientCancelInvoke;
    private static final MethodHandle clientReadN;
    private static final MethodHandle clientWriteN;
    private static final MethodHandle clientReadAlt;
    private static final MethodHandle clientWriteAlt;
    private static final MethodHandle clientReadReport;
    private static final MethodHandle clientParseReport;
    private static final MethodHandle clientReadUint;
    private static final MethodHandle clientWriteUint;
    private static final MethodHandle clientReadUint64;
    private static final MethodHandle clientWriteUint64;
    private static final MethodHandle clientReadUint128;
    private static final MethodHandle clientWriteUint128;
    private static final MethodHandle clientReadInt;
    private static final MethodHandle clientWriteInt;
    private static final MethodHandle clientReadInt64;
    private static final MethodHandle clientWriteInt64;
    private static final MethodHandle clientReadInt128;
    private static final MethodHandle clientWriteInt128;
    private static final MethodHandle clientWriteControl;
    private static final MethodHandle clientSelect;
    private static final MethodHandle clientSelectWithValue;
    private static final MethodHandle clientOperate;
    private static final MethodHandle clientControlCancel;
    private static final MethodHandle clientWriteControlCmd;
    private static final MethodHandle clientWriteControlTm;
    private static final MethodHandle clientTimeOperate;
    private static final MethodHandle clientControlNote;
    private static final MethodHandle parseControlNote;
    private static final MethodHandle clientParseControlNote;
    private static final MethodHandle clientReadBitstr;
    private static final MethodHandle clientWriteBitstr;
    private static final MethodHandle clientReadBitstrBytes;
    private static final MethodHandle clientWriteBitstrBytes;
    private static final MethodHandle clientReadVis;
    private static final MethodHandle clientWriteVis;
    private static final MethodHandle clientSetVisCap;
    private static final MethodHandle clientVisCap;
    private static final MethodHandle clientReadUtf8;
    private static final MethodHandle clientWriteUtf8;
    private static final MethodHandle clientWriteOctets;
    private static final MethodHandle clientReadOctets;
    private static final MethodHandle clientReadUtc;
    private static final MethodHandle clientWriteUtc;
    private static final MethodHandle clientNameCount;
    private static final MethodHandle clientNames;
    private static final MethodHandle clientNamesOf;
    private static final MethodHandle clientDirectory;
    private static final MethodHandle clientServerDir;
    private static final MethodHandle clientIdentify;
    private static final MethodHandle clientStatus;
    private static final MethodHandle clientDataDef;
    private static final MethodHandle clientDataDefText;
    private static final MethodHandle clientDatasetNames;
    private static final MethodHandle clientReadDataset;
    private static final MethodHandle clientDatasetDir;
    private static final MethodHandle clientCreateDataset;
    private static final MethodHandle clientWriteDataset;
    private static final MethodHandle clientDeleteDataset;
    private static final MethodHandle clientFileOpen;
    private static final MethodHandle clientFileRead;
    private static final MethodHandle clientFileClose;
    private static final MethodHandle clientFileDelete;
    private static final MethodHandle clientFileRename;
    private static final MethodHandle clientFileDir;
    private static final MethodHandle clientFileAttr;
    private static final MethodHandle clientFileObtain;
    private static final MethodHandle clientFileAdd;
    private static final MethodHandle clientSetFileChunk;
    private static final MethodHandle clientFileChunk;
    private static final MethodHandle clientFileGet;
    private static final MethodHandle clientGetRcb;
    private static final MethodHandle clientGetGocb;
    private static final MethodHandle clientGetSvcb;
    private static final MethodHandle clientGetSgcb;
    private static final MethodHandle clientSgSelectActive;
    private static final MethodHandle clientSgSelectEdit;
    private static final MethodHandle clientSgConfirm;
    private static final MethodHandle clientGetLcb;
    private static final MethodHandle clientCbEnable;
    private static final MethodHandle clientCbEnabled;
    private static final MethodHandle clientReportGi;
    private static final MethodHandle clientReportPurge;
    private static final MethodHandle clientReportSync;
    private static final MethodHandle clientReportOptflds;
    private static final MethodHandle clientReportTrgops;
    private static final MethodHandle clientReportBuftm;
    private static final MethodHandle clientReportIntgpd;
    private static final MethodHandle clientReportRptid;
    private static final MethodHandle clientReportDatset;
    private static final MethodHandle clientGocbMintime;
    private static final MethodHandle clientGocbMaxtime;
    private static final MethodHandle clientGocbGoid;
    private static final MethodHandle clientGocbDatset;
    private static final MethodHandle clientGocbFixed;
    private static final MethodHandle clientSvcbSmprate;
    private static final MethodHandle clientSvcbSvid;
    private static final MethodHandle clientSvcbSmpmod;
    private static final MethodHandle clientSvcbSmpsynch;
    private static final MethodHandle clientSvcbNoasdu;
    private static final MethodHandle clientSvcbOptflds;
    private static final MethodHandle clientSvcbFixed;
    private static final MethodHandle clientSvcbDatset;
    private static final MethodHandle clientLcbTrgops;
    private static final MethodHandle clientLcbIntgpd;
    private static final MethodHandle clientLcbBuftm;
    private static final MethodHandle clientLcbDatset;
    private static final MethodHandle clientLcbLogref;
    private static final MethodHandle clientLcbOptflds;
    private static final MethodHandle clientCbReserve;
    private static final MethodHandle clientCbReserved;
    private static final MethodHandle clientReadPhyaddr;
    private static final MethodHandle clientWritePhyaddr;
    private static final MethodHandle clientLogRead;
    private static final MethodHandle clientLogVars;
    private static final MethodHandle clientLogAfter;
    private static final MethodHandle clientLogClear;
    private static final MethodHandle clientLogStatus;
    private static final MethodHandle clientLogNames;
    private static final MethodHandle clientLnDir;
    private static final MethodHandle clientLnObjects;
    private static final MethodHandle clientDataDir;
    private static final MethodHandle clientReadAll;
    private static final MethodHandle clientAllCb;
    private static final MethodHandle clientAllCbValues;
    private static final MethodHandle clientLogByTime;
    private static final MethodHandle clientDsRef;
    private static final MethodHandle clientDsElement;
    private static final MethodHandle clientGooseRef;
    private static final MethodHandle clientGooseElement;
    private static final MethodHandle clientSvRef;
    private static final MethodHandle clientSvElement;
    private static final MethodHandle clientCancel;
    private static final MethodHandle clientAbort;
    private static final MethodHandle clientRelease;
    private static final MethodHandle clientLastError;
    private static final MethodHandle ethApdu;
    private static final MethodHandle ethApduQinq;
    private static final MethodHandle ethFind;
    private static final MethodHandle ethApduBody;
    private static final MethodHandle eth92hdr;
    private static final MethodHandle ethVlans;
    private static final MethodHandle ethTci;
    private static final MethodHandle ethMacs;
    private static final MethodHandle parseMac;
    private static final MethodHandle parseAppid;
    private static final MethodHandle editionName;
    private static final MethodHandle editionNs;
    private static final MethodHandle editionFromName;
    private static final MethodHandle editionFromScl;
    private static final MethodHandle editionAllows;
    private static final MethodHandle editionHas;
    private static final MethodHandle editionFeatName;
    private static final MethodHandle editionFeatures;
    private static final MethodHandle editionLatest;
    private static final MethodHandle editionCount;
    private static final MethodHandle editionAt;
    private static final MethodHandle editionNames;
    private static final MethodHandle editionBackwardOk;
    private static final MethodHandle editionMmsSuperset;
    private static final MethodHandle editionWireCompat;

    static {
        loadLibrary();
        CLinker linker = CLinker.getInstance();
        /* 返回库版本静态字符串，不要释放 */
        version = down(linker, "iec_version", MethodType.methodType(MemoryAddress.class),
                FunctionDescriptor.of(CLinker.C_POINTER));
        /* 把 IEC_ERR_* 译成短句 */
        strerror = down(linker, "iec_strerror", MethodType.methodType(MemoryAddress.class, int.class),
                FunctionDescriptor.of(CLinker.C_POINTER, CLinker.C_INT));
        /* 创建空模型，失败返回空 */
        modelCreate = down(linker, "iec_model_create", MethodType.methodType(MemoryAddress.class),
                FunctionDescriptor.of(CLinker.C_POINTER));
        /* 释放模型以及它拥有的报告缓冲、日志和文件副本 */
        modelDestroy = down(linker, "iec_model_destroy", MethodType.methodType(void.class, MemoryAddress.class),
                FunctionDescriptor.ofVoid(CLinker.C_POINTER));
        /* 从 SCL 文件装入模型 */
        loadFile = down(linker, "iec_model_load_file",
                MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class),
                FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER));
        /* 从 SCL 文件装入指定 IED 和 AccessPoint */
        loadFileIed = down(linker, "iec_model_load_file_ied",
                MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class,
                        MemoryAddress.class),
                FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER,
                        CLinker.C_POINTER));
        /* 装置侧改 GetServerStatus */
        setStatus = down(linker, "iec_model_set_status",
                MethodType.methodType(int.class, MemoryAddress.class, int.class, int.class),
                FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT, CLinker.C_INT));
        /* 逻辑设备个数（MMS 域名个数） */
        domainCount = down(linker, "iec_model_domain_count", MethodType.methodType(int.class, MemoryAddress.class),
                FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER));
        /* 第 index 个 MMS 域名，从 0 起 */
        domainName = down(linker, "iec_model_domain_name",
                MethodType.methodType(MemoryAddress.class, MemoryAddress.class, int.class),
                FunctionDescriptor.of(CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_INT));
        /* 指定逻辑设备下的逻辑节点个数 */
        lnCount = down(linker, "iec_model_ln_count",
                MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class),
                FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER));
        /* 第 index 个逻辑节点，从 0 起 */
        lnAt = down(linker, "iec_model_ln_at",
                MethodType.methodType(MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, int.class),
                FunctionDescriptor.of(CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_INT));
        /* 指定逻辑设备下的数据集个数 */
        datasetCount = down(linker, "iec_model_dataset_count",
                MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class),
                FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER));
        /* 第 index 个数据集 MMS 名 LN$name */
        datasetItem = down(linker, "iec_model_dataset_item",
                MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, int.class, MemoryAddress.class, long.class),
                FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_INT, CLinker.C_POINTER,
                        CLinker.C_LONG_LONG));
        /* 数据集成员个数 */
        datasetMemberCount = down(linker, "iec_model_dataset_member_count",
                MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class),
                FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER));
        /* 第 index 个数据集成员节点 */
        datasetMemberAt = down(linker, "iec_model_dataset_member_at",
                MethodType.methodType(MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, int.class),
                FunctionDescriptor.of(CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_INT));
        /* 非 0 表示 CreateDataSet 建的可删数据集 */
        datasetDynamic = down(linker, "iec_model_dataset_dynamic",
                MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class),
                FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER));
        /* 装置侧 CreateDataSet。members 是 char**。 */
        datasetCreate = down(linker, "iec_model_dataset_create",
                MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, int.class),
                FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_INT));
        /* 装置侧 DeleteDataSet。只能删动态数据集。 */
        datasetDelete = down(linker, "iec_model_dataset_delete",
                MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class),
                FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER));
        /* 装置侧改预配置数据集的成员。members 是 char**。 */
        datasetModify = down(linker, "iec_model_dataset_modify",
                MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, int.class),
                FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_INT));
        /* 装置侧 GetDataSetValues。 */
        datasetRead = down(linker, "iec_model_dataset_read",
                MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, long.class, MemoryAddress.class),
                FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_LONG_LONG, CLinker.C_POINTER));
        /* 装置侧 SetDataSetValues。 */
        datasetWrite = down(linker, "iec_model_dataset_write",
                MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, long.class),
                FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_LONG_LONG));
        modelNames = down(linker, "iec_model_names",
                MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, int.class, MemoryAddress.class, long.class),
                FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_INT, CLinker.C_POINTER, CLinker.C_LONG_LONG));
        serverDir = down(linker, "iec_model_server_dir",
                MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, long.class),
                FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_LONG_LONG));
        lnDir = down(linker, "iec_model_ln_dir",
                MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, long.class),
                FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_LONG_LONG));
        lnObjects = down(linker, "iec_model_ln_objects",
                MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, int.class, MemoryAddress.class, long.class),
                FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_INT, CLinker.C_POINTER, CLinker.C_LONG_LONG));
        datasetDir = down(linker, "iec_model_dataset_dir",
                MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, long.class),
                FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_LONG_LONG));
        dataDir = down(linker, "iec_model_data_dir",
                MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, long.class),
                FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_LONG_LONG));
        dataDef = down(linker, "iec_model_data_def",
                MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, long.class),
                FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_LONG_LONG));
        dataDefText = down(linker, "iec_model_data_def_text",
                MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, long.class),
                FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_LONG_LONG));
        dataRead = down(linker, "iec_model_data_read",
                MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, long.class, MemoryAddress.class),
                FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_LONG_LONG, CLinker.C_POINTER));
        dataWrite = down(linker, "iec_model_data_write",
                MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, long.class),
                FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_LONG_LONG));
        readAll = down(linker, "iec_model_read_all",
                MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, long.class, MemoryAddress.class),
                FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_LONG_LONG, CLinker.C_POINTER));
        allCb = down(linker, "iec_model_all_cb",
                MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, long.class),
                FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_LONG_LONG));
        allCbValues = down(linker, "iec_model_all_cb_values",
                MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, long.class, MemoryAddress.class),
                FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_LONG_LONG, CLinker.C_POINTER));
        controlCount = down(linker, "iec_control_count",
                MethodType.methodType(int.class, MemoryAddress.class),
                FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER));
        controlRef = down(linker, "iec_control_ref",
                MethodType.methodType(int.class, MemoryAddress.class, int.class, MemoryAddress.class, long.class),
                FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT, CLinker.C_POINTER, CLinker.C_LONG_LONG));
        controlSelected = down(linker, "iec_control_selected",
                MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class),
                FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER));
        controlRemainMs = down(linker, "iec_control_remain_ms",
                MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class),
                FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER));
        controlTimed = down(linker, "iec_control_timed",
                MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class),
                FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER));
        controlOperTm = down(linker, "iec_control_oper_tm",
                MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class),
                FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER));
        controlTimedRemainS = down(linker, "iec_control_timed_remain_s",
                MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class),
                FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER));
        controlModel = down(linker, "iec_control_model",
                MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class),
                FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER));
        nodeSubOn = down(linker, "iec_node_sub_on",
                MethodType.methodType(int.class, MemoryAddress.class),
                FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER));
        nodeSubQuality = down(linker, "iec_node_sub_quality",
                MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class),
                FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER));
        setUtf8 = down(linker, "iec_node_set_utf8",
                MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class),
                FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER));
        getUtf8 = down(linker, "iec_node_get_utf8",
                MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, long.class),
                FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_LONG_LONG));
        setBtime = down(linker, "iec_node_set_btime",
                MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class),
                FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER));
        getBtime = down(linker, "iec_node_get_btime",
                MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class),
                FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER));
        identify = down(linker, "iec_model_identify",
                MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, long.class, MemoryAddress.class, long.class, MemoryAddress.class, long.class),
                FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_LONG_LONG, CLinker.C_POINTER, CLinker.C_LONG_LONG, CLinker.C_POINTER, CLinker.C_LONG_LONG));
        status = down(linker, "iec_model_status",
                MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class),
                FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER));
        dsRef = down(linker, "iec_model_ds_ref",
                MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, int.class, MemoryAddress.class, long.class),
                FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_INT, CLinker.C_POINTER, CLinker.C_LONG_LONG));
        dsElement = down(linker, "iec_model_ds_element",
                MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class),
                FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER));
        gooseRef = down(linker, "iec_goose_ref",
                MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, int.class, MemoryAddress.class, long.class),
                FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_INT, CLinker.C_POINTER, CLinker.C_LONG_LONG));
        gooseElement = down(linker, "iec_goose_element",
                MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class),
                FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER));
        svRef = down(linker, "iec_sv_ref",
                MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, int.class, MemoryAddress.class, long.class),
                FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_INT, CLinker.C_POINTER, CLinker.C_LONG_LONG));
        svElement = down(linker, "iec_sv_element",
                MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class),
                FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER));
        logStatus = down(linker, "iec_log_status",
                MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class),
                FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER));
        /* 按 ref（domain/LN.DO.DA）查找节点 */
        find = down(linker, "iec_model_find",
                MethodType.methodType(MemoryAddress.class, MemoryAddress.class, MemoryAddress.class),
                FunctionDescriptor.of(CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER));
        /* 写布尔叶子；种类不符返回 IEC_ERR_TYPE */
        setBool = down(linker, "iec_node_set_bool", MethodType.methodType(int.class, MemoryAddress.class, int.class),
                FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT));
        /* 读布尔叶子到 value */
        getBool = down(linker, "iec_node_get_bool",
                MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class),
                FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER));
        /* 写浮点叶子 */
        setFloat = down(linker, "iec_node_set_float",
                MethodType.methodType(int.class, MemoryAddress.class, float.class),
                FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_FLOAT));
        /* 读浮点叶子 */
        getFloat = down(linker, "iec_node_get_float",
                MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class),
                FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER));
        /* 模型里报告控制块实例个数 */
        reportCount = down(linker, "iec_report_count", MethodType.methodType(int.class, MemoryAddress.class),
                FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER));
        /* 第 index 个报告实例的 RptID */
        reportId = down(linker, "iec_report_id",
                MethodType.methodType(MemoryAddress.class, MemoryAddress.class, int.class),
                FunctionDescriptor.of(CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_INT));
        /* 第 index 个报告实例的 MMS 名 LN$BR$name 或 LN$RP$name */
        reportItem = down(linker, "iec_report_item",
                MethodType.methodType(int.class, MemoryAddress.class, int.class, MemoryAddress.class, long.class),
                FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT, CLinker.C_POINTER, CLinker.C_LONG_LONG));
        /* 第 index 个报告实例的 DatSet */
        reportDatset = down(linker, "iec_report_datset",
                MethodType.methodType(MemoryAddress.class, MemoryAddress.class, int.class),
                FunctionDescriptor.of(CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_INT));
        /* 第 index 个报告实例的 ConfRev */
        reportConfRev = down(linker, "iec_report_conf_rev",
                MethodType.methodType(int.class, MemoryAddress.class, int.class),
                FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT));
        /* 第 index 个报告实例是否已使能 */
        reportEnabled = down(linker, "iec_report_enabled",
                MethodType.methodType(int.class, MemoryAddress.class, int.class),
                FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT));
        /* 装置侧读第 index 个报告实例当前各属性 */
        reportInfo = down(linker, "iec_report_info",
                MethodType.methodType(int.class, MemoryAddress.class, int.class, MemoryAddress.class),
                FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT, CLinker.C_POINTER));
        reportSetOptflds = down(linker, "iec_report_set_optflds",
                MethodType.methodType(int.class, MemoryAddress.class, int.class, int.class),
                FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT, CLinker.C_INT));
        reportSetTrgops = down(linker, "iec_report_set_trgops",
                MethodType.methodType(int.class, MemoryAddress.class, int.class, int.class),
                FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT, CLinker.C_INT));
        reportSetBuftm = down(linker, "iec_report_set_buftm",
                MethodType.methodType(int.class, MemoryAddress.class, int.class, int.class),
                FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT, CLinker.C_INT));
        reportSetIntgpd = down(linker, "iec_report_set_intgpd",
                MethodType.methodType(int.class, MemoryAddress.class, int.class, int.class),
                FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT, CLinker.C_INT));
        reportSetRptid = down(linker, "iec_report_set_rptid",
                MethodType.methodType(int.class, MemoryAddress.class, int.class, MemoryAddress.class),
                FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT, CLinker.C_POINTER));
        reportSetDatset = down(linker, "iec_report_set_datset",
                MethodType.methodType(int.class, MemoryAddress.class, int.class, MemoryAddress.class),
                FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT, CLinker.C_POINTER));
        reportReserve = down(linker, "iec_report_reserve",
                MethodType.methodType(int.class, MemoryAddress.class, int.class, int.class, int.class),
                FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT, CLinker.C_INT, CLinker.C_INT));
        reportReserved = down(linker, "iec_report_reserved",
                MethodType.methodType(int.class, MemoryAddress.class, int.class, MemoryAddress.class),
                FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT, CLinker.C_POINTER));
        /* 模型里 GOOSE 控制块个数 */
        gooseCount = down(linker, "iec_goose_count", MethodType.methodType(int.class, MemoryAddress.class),
                FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER));
        /* 第 index 个 GoCB 的 GoID */
        gooseId = down(linker, "iec_goose_id",
                MethodType.methodType(MemoryAddress.class, MemoryAddress.class, int.class),
                FunctionDescriptor.of(CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_INT));
        /* 第 index 个 GoCB 的 MMS 名 LN$GO$name */
        gooseItem = down(linker, "iec_goose_item",
                MethodType.methodType(int.class, MemoryAddress.class, int.class, MemoryAddress.class, long.class),
                FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT, CLinker.C_POINTER, CLinker.C_LONG_LONG));
        /* 第 index 个 GoCB 的 DatSet */
        gooseDatset = down(linker, "iec_goose_datset",
                MethodType.methodType(MemoryAddress.class, MemoryAddress.class, int.class),
                FunctionDescriptor.of(CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_INT));
        /* 第 index 个 GoCB 的 ConfRev */
        gooseConfRev = down(linker, "iec_goose_conf_rev",
                MethodType.methodType(int.class, MemoryAddress.class, int.class),
                FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT));
        /* 第 index 个 GoCB 是否正在发布 */
        gooseEnabled = down(linker, "iec_goose_enabled",
                MethodType.methodType(int.class, MemoryAddress.class, int.class),
                FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT));
        /* 第 index 个 GoCB 当前 stNum */
        gooseStNum = down(linker, "iec_goose_st_num",
                MethodType.methodType(int.class, MemoryAddress.class, int.class),
                FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT));
        /* 第 index 个 GoCB 当前 sqNum */
        gooseSqNum = down(linker, "iec_goose_sq_num",
                MethodType.methodType(int.class, MemoryAddress.class, int.class),
                FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT));
        /* 装置侧读第 index 个 GoCB 当前各属性 */
        gooseInfo = down(linker, "iec_goose_info",
                MethodType.methodType(int.class, MemoryAddress.class, int.class, MemoryAddress.class),
                FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT, CLinker.C_POINTER));
        gooseSetMinMs = down(linker, "iec_goose_set_min_ms",
                MethodType.methodType(int.class, MemoryAddress.class, int.class, int.class),
                FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT, CLinker.C_INT));
        gooseSetMaxMs = down(linker, "iec_goose_set_max_ms",
                MethodType.methodType(int.class, MemoryAddress.class, int.class, int.class),
                FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT, CLinker.C_INT));
        gooseSetId = down(linker, "iec_goose_set_id",
                MethodType.methodType(int.class, MemoryAddress.class, int.class, MemoryAddress.class),
                FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT, CLinker.C_POINTER));
        gooseSetDatset = down(linker, "iec_goose_set_datset",
                MethodType.methodType(int.class, MemoryAddress.class, int.class, MemoryAddress.class),
                FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT, CLinker.C_POINTER));
        /* 模型里采样值控制块个数 */
        svCount = down(linker, "iec_sv_count", MethodType.methodType(int.class, MemoryAddress.class),
                FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER));
        /* 第 index 个 SvCB 的 svID */
        svId = down(linker, "iec_sv_id",
                MethodType.methodType(MemoryAddress.class, MemoryAddress.class, int.class),
                FunctionDescriptor.of(CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_INT));
        /* 第 index 个 SvCB 的 MMS 名 */
        svItem = down(linker, "iec_sv_item",
                MethodType.methodType(int.class, MemoryAddress.class, int.class, MemoryAddress.class, long.class),
                FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT, CLinker.C_POINTER, CLinker.C_LONG_LONG));
        /* 第 index 个 SvCB 的 DatSet */
        svDatset = down(linker, "iec_sv_datset",
                MethodType.methodType(MemoryAddress.class, MemoryAddress.class, int.class),
                FunctionDescriptor.of(CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_INT));
        /* 第 index 个 SvCB 的 ConfRev */
        svConfRev = down(linker, "iec_sv_conf_rev",
                MethodType.methodType(int.class, MemoryAddress.class, int.class),
                FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT));
        /* 第 index 个 SvCB 是否正在发布 */
        svEnabled = down(linker, "iec_sv_enabled",
                MethodType.methodType(int.class, MemoryAddress.class, int.class),
                FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT));
        /* 第 index 个 SvCB 当前 smpCnt */
        svSmpCnt = down(linker, "iec_sv_smp_cnt",
                MethodType.methodType(int.class, MemoryAddress.class, int.class),
                FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT));
        /* 第 index 个 SvCB 的 SmpRate */
        svSmpRate = down(linker, "iec_sv_smp_rate",
                MethodType.methodType(int.class, MemoryAddress.class, int.class),
                FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT));
        /* 第 index 个 SvCB 的 SmpMod */
        svSmpMod = down(linker, "iec_sv_smp_mod",
                MethodType.methodType(int.class, MemoryAddress.class, int.class),
                FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT));
        /* 第 index 个 SvCB 的 noASDU */
        svNoasdu = down(linker, "iec_sv_noasdu",
                MethodType.methodType(int.class, MemoryAddress.class, int.class),
                FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT));
        /* 装置侧读第 index 个 SvCB 当前各属性 */
        svInfo = down(linker, "iec_sv_info",
                MethodType.methodType(int.class, MemoryAddress.class, int.class, MemoryAddress.class),
                FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT, CLinker.C_POINTER));
        svSetSmpRate = down(linker, "iec_sv_set_smp_rate",
                MethodType.methodType(int.class, MemoryAddress.class, int.class, int.class),
                FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT, CLinker.C_INT));
        svSetId = down(linker, "iec_sv_set_id",
                MethodType.methodType(int.class, MemoryAddress.class, int.class, MemoryAddress.class),
                FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT, CLinker.C_POINTER));
        svSetSmpMod = down(linker, "iec_sv_set_smp_mod",
                MethodType.methodType(int.class, MemoryAddress.class, int.class, int.class),
                FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT, CLinker.C_INT));
        svSetSmpSynch = down(linker, "iec_sv_set_smp_synch",
                MethodType.methodType(int.class, MemoryAddress.class, int.class, int.class),
                FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT, CLinker.C_INT));
        svSetDatset = down(linker, "iec_sv_set_datset",
                MethodType.methodType(int.class, MemoryAddress.class, int.class, MemoryAddress.class),
                FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT, CLinker.C_POINTER));
        svReserve = down(linker, "iec_sv_reserve",
                MethodType.methodType(int.class, MemoryAddress.class, int.class, int.class, int.class),
                FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT, CLinker.C_INT, CLinker.C_INT));
        svReserved = down(linker, "iec_sv_reserved",
                MethodType.methodType(int.class, MemoryAddress.class, int.class, MemoryAddress.class),
                FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT, CLinker.C_POINTER));
        /* 模型里日志控制块个数 */
        lcbCount = down(linker, "iec_lcb_count", MethodType.methodType(int.class, MemoryAddress.class),
                FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER));
        /* 第 index 个 LCB 的 LogRef（SCL logName） */
        lcbId = down(linker, "iec_lcb_id",
                MethodType.methodType(MemoryAddress.class, MemoryAddress.class, int.class),
                FunctionDescriptor.of(CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_INT));
        /* 第 index 个 LCB 的 MMS 名 LN$LG$name */
        lcbItem = down(linker, "iec_lcb_item",
                MethodType.methodType(int.class, MemoryAddress.class, int.class, MemoryAddress.class, long.class),
                FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT, CLinker.C_POINTER, CLinker.C_LONG_LONG));
        /* 第 index 个 LCB 的 DatSet */
        lcbDatset = down(linker, "iec_lcb_datset",
                MethodType.methodType(MemoryAddress.class, MemoryAddress.class, int.class),
                FunctionDescriptor.of(CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_INT));
        /* 第 index 个 LCB 是否记日志 */
        lcbEnabled = down(linker, "iec_lcb_enabled",
                MethodType.methodType(int.class, MemoryAddress.class, int.class),
                FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT));
        /* 装置侧打开或关闭日志记录 */
        lcbEnable = down(linker, "iec_lcb_enable",
                MethodType.methodType(int.class, MemoryAddress.class, int.class, int.class),
                FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT, CLinker.C_INT));
        /* 装置侧读第 index 个 LCB 当前各属性 */
        lcbInfo = down(linker, "iec_lcb_info",
                MethodType.methodType(int.class, MemoryAddress.class, int.class, MemoryAddress.class),
                FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT, CLinker.C_POINTER));
        lcbSetTrgops = down(linker, "iec_lcb_set_trgops",
                MethodType.methodType(int.class, MemoryAddress.class, int.class, int.class),
                FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT, CLinker.C_INT));
        lcbSetIntgpd = down(linker, "iec_lcb_set_intgpd",
                MethodType.methodType(int.class, MemoryAddress.class, int.class, int.class),
                FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT, CLinker.C_INT));
        lcbSetBuftm = down(linker, "iec_lcb_set_buftm",
                MethodType.methodType(int.class, MemoryAddress.class, int.class, int.class),
                FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT, CLinker.C_INT));
        lcbSetDatset = down(linker, "iec_lcb_set_datset",
                MethodType.methodType(int.class, MemoryAddress.class, int.class, MemoryAddress.class),
                FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT, CLinker.C_POINTER));
        lcbSetLogref = down(linker, "iec_lcb_set_logref",
                MethodType.methodType(int.class, MemoryAddress.class, int.class, MemoryAddress.class),
                FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT, CLinker.C_POINTER));
        lcbSetOptflds = down(linker, "iec_lcb_set_optflds",
                MethodType.methodType(int.class, MemoryAddress.class, int.class, int.class),
                FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT, CLinker.C_INT));
        logWrite = down(linker, "iec_log_write",
                MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class),
                FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER));
        logCount = down(linker, "iec_log_count",
                MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class),
                FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER));
        logRead = down(linker, "iec_log_read",
                MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, long.class),
                FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_LONG_LONG));
        logAfter = down(linker, "iec_log_after",
                MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, long.class, MemoryAddress.class, long.class),
                FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_LONG_LONG, CLinker.C_POINTER, CLinker.C_LONG_LONG));
        logByTime = down(linker, "iec_log_by_time",
                MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, int.class, int.class, MemoryAddress.class, long.class),
                FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_INT, CLinker.C_INT, CLinker.C_POINTER, CLinker.C_LONG_LONG));
        logClear = down(linker, "iec_log_clear",
                MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class),
                FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER));
        logNames = down(linker, "iec_log_names",
                MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, long.class),
                FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_LONG_LONG));
        fileCount = down(linker, "iec_file_count",
                MethodType.methodType(int.class, MemoryAddress.class),
                FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER));
        fileName = down(linker, "iec_file_name",
                MethodType.methodType(int.class, MemoryAddress.class, int.class, MemoryAddress.class, long.class),
                FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT, CLinker.C_POINTER, CLinker.C_LONG_LONG));
        fileDir = down(linker, "iec_file_dir",
                MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, long.class),
                FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_LONG_LONG));
        fileAttr = down(linker, "iec_file_attr",
                MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class),
                FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER));
        fileObtain = down(linker, "iec_file_obtain",
                MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class),
                FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER));
        setFileChunk = down(linker, "iec_model_set_file_chunk",
                MethodType.methodType(int.class, MemoryAddress.class, long.class),
                FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_LONG_LONG));
        fileChunk = down(linker, "iec_model_file_chunk",
                MethodType.methodType(long.class, MemoryAddress.class),
                FunctionDescriptor.of(CLinker.C_LONG_LONG, CLinker.C_POINTER));
        setObtainQueue = down(linker, "iec_model_set_obtain_queue",
                MethodType.methodType(int.class, MemoryAddress.class, int.class),
                FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT));
        obtainQueue = down(linker, "iec_model_obtain_queue",
                MethodType.methodType(int.class, MemoryAddress.class),
                FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER));
        /* 装置侧读定值组控制块当前各属性 */
        sgcbInfo = down(linker, "iec_sgcb_info",
                MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class),
                FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER));
        /* 按模型创建 MMS 服务端，失败返回空 */
        serverCreate = down(linker, "iec_server_create", MethodType.methodType(MemoryAddress.class, MemoryAddress.class),
                FunctionDescriptor.of(CLinker.C_POINTER, CLinker.C_POINTER));
        /* 关闭监听并释放服务端 */
        serverDestroy = down(linker, "iec_server_destroy", MethodType.methodType(void.class, MemoryAddress.class),
                FunctionDescriptor.ofVoid(CLinker.C_POINTER));
        /* 绑定 IP/端口开始监听；port 为 0 由系统分配 */
        serverListen = down(linker, "iec_server_listen",
                MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, short.class),
                FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_SHORT));
        /* 读实际监听端口 */
        serverPort = down(linker, "iec_server_port", MethodType.methodType(short.class, MemoryAddress.class),
                FunctionDescriptor.of(CLinker.C_SHORT, CLinker.C_POINTER));
        /* 在调用线程处理一次套接字事件 */
        serverPoll = down(linker, "iec_server_poll", MethodType.methodType(int.class, MemoryAddress.class, int.class),
                FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT));
        serverSetNonblock = down(linker, "iec_server_set_nonblock",
                MethodType.methodType(int.class, MemoryAddress.class, int.class),
                FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT));
        serverNonblock = down(linker, "iec_server_nonblock", MethodType.methodType(int.class, MemoryAddress.class),
                FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER));
        /* 服务端主动 Abort；conn_id 为 0 表示全部已关联连接 */
        serverAbort = down(linker, "iec_server_abort",
                MethodType.methodType(int.class, MemoryAddress.class, int.class),
                FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT));
        /* 请求停止 poll 循环 */
        serverStop = down(linker, "iec_server_request_stop", MethodType.methodType(void.class, MemoryAddress.class),
                FunctionDescriptor.ofVoid(CLinker.C_POINTER));
        /* 服务端是否仍在运行 */
        serverRunning = down(linker, "iec_server_running", MethodType.methodType(int.class, MemoryAddress.class),
                FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER));
        /* 创建 MMS 客户端，失败返回空 */
        clientCreate = down(linker, "iec_client_create", MethodType.methodType(MemoryAddress.class),
                FunctionDescriptor.of(CLinker.C_POINTER));
        /* 关闭连接并释放客户端 */
        clientDestroy = down(linker, "iec_client_destroy", MethodType.methodType(void.class, MemoryAddress.class),
                FunctionDescriptor.ofVoid(CLinker.C_POINTER));
        /* 完成 COTP 和 MMS 关联 */
        clientConnect = down(linker, "iec_client_connect",
                MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, short.class, int.class),
                FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_SHORT, CLinker.C_INT));
        /* 关闭连接，不释放客户端对象 */
        clientClose = down(linker, "iec_client_close", MethodType.methodType(void.class, MemoryAddress.class),
                FunctionDescriptor.ofVoid(CLinker.C_POINTER));
        /* 读 MMS 布尔叶子 */
        clientReadBool = down(linker, "iec_client_read_bool",
                MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class),
                FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER));
        /* 写 MMS 布尔叶子 */
        clientWriteBool = down(linker, "iec_client_write_bool",
                MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, int.class),
                FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_INT));
        /* 读 MMS 浮点叶子 */
        clientReadFloat = down(linker, "iec_client_read_float",
                MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class),
                FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER));
        /* 写 MMS 浮点叶子 */
        clientWriteFloat = down(linker, "iec_client_write_float",
                MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, float.class),
                FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_FLOAT));
        /* 读 MMS FLOAT64 叶子；32 位浮点会提升成 double */
        clientReadDouble = down(linker, "iec_client_read_double",
                MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class),
                FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER));
        /* 写 MMS FLOAT64 叶子 */
        clientWriteDouble = down(linker, "iec_client_write_double",
                MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, double.class),
                FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_DOUBLE));
        /* 安装日志挂钩。fn 为 NULL 表示库不再上报。user 原样传给 fn。 */
        setLogHook = down(linker, "iec_set_log_hook", MethodType.methodType(void.class, MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.ofVoid(CLinker.C_POINTER, CLinker.C_POINTER));
        /* 只上报 level 小于等于该值的记录。缺省 IEC_LOG_INFO。GOOSE/SV 热路径只用 ERROR。 */
        setLogLevel = down(linker, "iec_set_log_level", MethodType.methodType(void.class, int.class), FunctionDescriptor.ofVoid(CLinker.C_INT));
        /* 当前日志上报上限。 */
        logLevel = down(linker, "iec_log_level", MethodType.methodType(int.class), FunctionDescriptor.of(CLinker.C_INT));
        /* 把日志级别数值译成短名。 */
        logLevelName = down(linker, "iec_log_level_name", MethodType.methodType(MemoryAddress.class, int.class), FunctionDescriptor.of(CLinker.C_POINTER, CLinker.C_INT));
        /* 本库实现的 8-1 通讯剖面（IPv4/IPv6 MMS、TLS、GOOSE、SV）。静态串，不要释放。 */
        commProfiles = down(linker, "iec_comm_profiles", MethodType.methodType(MemoryAddress.class), FunctionDescriptor.of(CLinker.C_POINTER));
        /* 功能约束两字母名，如 ST。未知返回空串。 */
        fcName = down(linker, "iec_fc_name", MethodType.methodType(MemoryAddress.class, int.class), FunctionDescriptor.of(CLinker.C_POINTER, CLinker.C_INT));
        /* 数据种类短名，如 bool。未知返回空串。 */
        kindName = down(linker, "iec_kind_name", MethodType.methodType(MemoryAddress.class, int.class), FunctionDescriptor.of(CLinker.C_POINTER, CLinker.C_INT));
        /* 上线自检：版本表、短名解析、关键能力位。失败返回负数。 */
        commReady = down(linker, "iec_comm_ready", MethodType.methodType(int.class), FunctionDescriptor.of(CLinker.C_INT));
        /* 把当前 UTC 写入 utc[8]。布局见 iec_time_from_unix。 */
        timeNow = down(linker, "iec_time_now", MethodType.methodType(void.class, MemoryAddress.class), FunctionDescriptor.ofVoid(CLinker.C_POINTER));
        /* 由 Unix 秒 seconds、微秒 usec 组装 8 字节 UTC。not_sync 非 0 时置时钟未同步位。 */
        timeFromUnix = down(linker, "iec_time_from_unix", MethodType.methodType(void.class, int.class, int.class, int.class, MemoryAddress.class), FunctionDescriptor.ofVoid(CLinker.C_INT, CLinker.C_INT, CLinker.C_INT, CLinker.C_POINTER));
        /* 从 8 字节 UTC 取出 Unix 秒。utc 可空，返回 0。分数和品质忽略。 */
        timeToUnix = down(linker, "iec_time_to_unix", MethodType.methodType(int.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER));
        /* 写 UTC 第 8 字节时间品质：闰秒已知、时钟故障、未同步、精度（0–24 有效位，31 未规定）。 */
        timeSetQuality = down(linker, "iec_time_set_quality", MethodType.methodType(void.class, MemoryAddress.class, int.class, int.class, int.class, int.class), FunctionDescriptor.ofVoid(CLinker.C_POINTER, CLinker.C_INT, CLinker.C_INT, CLinker.C_INT, CLinker.C_INT));
        /* 读时间精度（低 5 位）。utc 可空，返回 31。 */
        timeAccuracy = down(linker, "iec_time_accuracy", MethodType.methodType(int.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER));
        /* 时钟未同步位。 */
        timeNotSync = down(linker, "iec_time_not_sync", MethodType.methodType(int.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER));
        /* 单调毫秒，用于超时和重传，会回绕。 */
        monoMs = down(linker, "iec_mono_ms", MethodType.methodType(int.class), FunctionDescriptor.of(CLinker.C_INT));
        /* 从内存中的 SCL 文本装入模型。 */
        modelLoadMemory = down(linker, "iec_model_load_memory", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, long.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_LONG_LONG));
        /* 从内存 SCL 装入指定 IED 和 AccessPoint。ied/ap 空表示第一个。 同一模型已经装过返回 IEC_ERR_STATE。装入失败时模型恢复为空。 */
        modelLoadMemoryIed = down(linker, "iec_model_load_memory_ied", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, long.class, MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_LONG_LONG, CLinker.C_POINTER, CLinker.C_POINTER));
        /* 列出 SCL 文本里全部 IED 名，每行一个。buf 装不下返回 IEC_ERR_ARG。SCL 正文必须是合法 UTF-8，且不能夹 0。 */
        sclIedNames = down(linker, "iec_scl_ied_names", MethodType.methodType(int.class, MemoryAddress.class, long.class, MemoryAddress.class, long.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_LONG_LONG, CLinker.C_POINTER, CLinker.C_LONG_LONG));
        /* 列出某个 IED 的 AccessPoint 名。ied 空表示第一个 IED。找不到 IED 返回 IEC_ERR_NOT_FOUND。 */
        sclApNames = down(linker, "iec_scl_ap_names", MethodType.methodType(int.class, MemoryAddress.class, long.class, MemoryAddress.class, MemoryAddress.class, long.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_LONG_LONG, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_LONG_LONG));
        /* 从 SCL 文件列出 IED 名。 */
        sclIedNamesFile = down(linker, "iec_scl_ied_names_file", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, long.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_LONG_LONG));
        /* 从 SCL 文件列出 AccessPoint 名。 */
        sclApNamesFile = down(linker, "iec_scl_ap_names_file", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, long.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_LONG_LONG));
        /* 按 MMS 对象名查找。item 形如 LN$FC$DO$DA；fc 写出功能约束，可空。找不到 IEC_ERR_NOT_FOUND。 */
        modelLookupMms = down(linker, "iec_model_lookup_mms", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, long.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_LONG_LONG));
        /* SCL 的 IED 名、AccessPoint 名。没装模型时为空串。 */
        modelIedName = down(linker, "iec_model_ied_name", MethodType.methodType(MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_POINTER, CLinker.C_POINTER));
        /* 读 SCL AccessPoint 名。 */
        modelApName = down(linker, "iec_model_ap_name", MethodType.methodType(MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_POINTER, CLinker.C_POINTER));
        /* ConnectedAP Address 的 IPv4。没写过则 dst 为空串。缓冲不够返回 IEC_ERR_ARG，不截断。 */
        modelIp = down(linker, "iec_model_ip", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, long.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_LONG_LONG));
        /* 读 ConnectedAP 的 IP-SUBNET。 */
        modelIpSubnet = down(linker, "iec_model_ip_subnet", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, long.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_LONG_LONG));
        /* 读 ConnectedAP 的 IP-GATEWAY。 */
        modelIpGateway = down(linker, "iec_model_ip_gateway", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, long.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_LONG_LONG));
        /* ConnectedAP Address 的 IPv6。schema 要求 8 组十六进制。没写过则空串。缓冲不够失败。 */
        modelIpv6 = down(linker, "iec_model_ipv6", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, long.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_LONG_LONG));
        /* 读 ConnectedAP 的 IPv6-SUBNET。 */
        modelIpv6Subnet = down(linker, "iec_model_ipv6_subnet", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, long.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_LONG_LONG));
        /* 读 ConnectedAP 的 IPv6-GATEWAY。 */
        modelIpv6Gateway = down(linker, "iec_model_ipv6_gateway", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, long.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_LONG_LONG));
        /* SCL 的 MMS-Port 或 IP-TCP-PORT。没写过返回 102。 */
        modelMmsPort = down(linker, "iec_model_mms_port", MethodType.methodType(short.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_SHORT, CLinker.C_POINTER));
        /* Server timeout 秒。没装 Server 时返回 0，表示不按 SCL 断开空闲关联。 */
        modelServerTimeout = down(linker, "iec_model_server_timeout", MethodType.methodType(int.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER));
        /* Server Authentication 位，见 IEC_AUTH_*。没装 Authentication 时为 0。 */
        modelAuth = down(linker, "iec_model_auth", MethodType.methodType(int.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER));
        /* SCL Services 能力位，见 IEC_SVC_*。文件没写 Services 时返回 IEC_SVC_ALL。 */
        modelServices = down(linker, "iec_model_services", MethodType.methodType(int.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER));
        /* ValueHandling setToRO。没写时返回 0。为 true 时允许写 valKind=RO。 */
        modelSetToRo = down(linker, "iec_model_set_to_ro", MethodType.methodType(int.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER));
        /* DynAssociation max。没写时返回 0xffffffff。 */
        modelAssocMax = down(linker, "iec_model_assoc_max", MethodType.methodType(int.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER));
        /* ConfDataSet max。没写 Services 或没写 ConfDataSet 时返回 0xffffffff。 */
        modelConfDsMax = down(linker, "iec_model_conf_ds_max", MethodType.methodType(int.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER));
        /* ConfDataSet maxAttributes。没写该属性时返回 0xffffffff。 */
        modelConfDsAttr = down(linker, "iec_model_conf_ds_attr", MethodType.methodType(int.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER));
        /* DynDataSet max。没写 DynDataSet 时返回 0xffffffff；CreateDataSet 仍按 256 封顶。 */
        modelDynDsMax = down(linker, "iec_model_dyn_ds_max", MethodType.methodType(int.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER));
        /* DynDataSet maxAttributes。没写该属性时返回 0xffffffff；CreateDataSet 仍按 256 封顶。 */
        modelDynDsAttr = down(linker, "iec_model_dyn_ds_attr", MethodType.methodType(int.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER));
        /* 读 ConfDataSet modify。没写 Services 时为 1。 */
        modelConfDsModify = down(linker, "iec_model_conf_ds_modify", MethodType.methodType(int.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER));
        /* ConfReportControl / ConfLogControl / GOOSE / SMVsc 的 max。未声明时为 0xffffffff。 */
        modelRptMax = down(linker, "iec_model_rpt_max", MethodType.methodType(int.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER));
        /* ConfReportControl maxBuf：BRCB 实例上限。没写时返回 0xffffffff。缓冲槽按 1024 条分配。 */
        modelRptMaxBuf = down(linker, "iec_model_rpt_max_buf", MethodType.methodType(int.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER));
        /* ConfReportControl bufConf。没写时返回 0。 */
        modelRptBufConf = down(linker, "iec_model_rpt_buf_conf", MethodType.methodType(int.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER));
        /* SMVsc deliveryConf。没写时返回 0。 */
        modelSvDeliveryConf = down(linker, "iec_model_sv_delivery_conf", MethodType.methodType(int.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER));
        /* ConfSG resvTms。没写时返回 0。 */
        modelSgConfResv = down(linker, "iec_model_sg_conf_resv", MethodType.methodType(int.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER));
        /* CommProt ipv6。没写 CommProt 时返回 0。 */
        modelCommIpv6 = down(linker, "iec_model_comm_ipv6", MethodType.methodType(int.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER));
        /* FileHandling ftp / ftps。没写时返回 0。本库不实现 FTP，只记下声明。 */
        modelFileFtp = down(linker, "iec_model_file_ftp", MethodType.methodType(int.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER));
        /* 读 FileHandling ftps。 */
        modelFileFtps = down(linker, "iec_model_file_ftps", MethodType.methodType(int.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER));
        /* 读 ClientServices 能力位。 */
        modelClientServices = down(linker, "iec_model_client_services", MethodType.methodType(int.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER));
        /* ClientServices maxAttributes / maxReports / maxGOOSE / maxSMV。没写时返回 0xffffffff。 */
        modelClientMaxAttr = down(linker, "iec_model_client_max_attr", MethodType.methodType(int.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER));
        /* 读 ClientServices maxReports。 */
        modelClientMaxReports = down(linker, "iec_model_client_max_reports", MethodType.methodType(int.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER));
        /* 读 ClientServices maxGOOSE。 */
        modelClientMaxGoose = down(linker, "iec_model_client_max_goose", MethodType.methodType(int.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER));
        /* 读 ClientServices maxSMV。 */
        modelClientMaxSmv = down(linker, "iec_model_client_max_smv", MethodType.methodType(int.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER));
        /* SupSubscription maxGo / maxSv。没写时返回 0xffffffff。 */
        modelSubGooseMax = down(linker, "iec_model_sub_goose_max", MethodType.methodType(int.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER));
        /* 读 SupSubscription maxSv。 */
        modelSubSvMax = down(linker, "iec_model_sub_sv_max", MethodType.methodType(int.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER));
        /* ConfSigRef max。没写时返回 0xffffffff。 */
        modelSigrefMax = down(linker, "iec_model_sigref_max", MethodType.methodType(int.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER));
        /* RedProt 位，见 IEC_RED_*。没写时返回 0。 */
        modelRedProt = down(linker, "iec_model_red_prot", MethodType.methodType(int.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER));
        /* TimeSyncProt 位，见 IEC_TSYNC_*。没写时返回 0。本库不做 SNTP，只记下声明。 */
        modelTimeSync = down(linker, "iec_model_time_sync", MethodType.methodType(int.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER));
        /* GSESettings / SMVSettings kdaParticipant。没写时返回 0。 */
        modelGooseKda = down(linker, "iec_model_goose_kda", MethodType.methodType(int.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER));
        /* 读 SMVSettings kdaParticipant。 */
        modelSvKda = down(linker, "iec_model_sv_kda", MethodType.methodType(int.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER));
        /* 读 ConfLogControl max。未声明时为 0xffffffff。 */
        modelLogMax = down(linker, "iec_model_log_max", MethodType.methodType(int.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER));
        /* 读 GOOSE max。未声明时为 0xffffffff。 */
        modelGooseMax = down(linker, "iec_model_goose_max", MethodType.methodType(int.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER));
        /* 读 SMVsc max。未声明时为 0xffffffff。 */
        modelSvMax = down(linker, "iec_model_sv_max", MethodType.methodType(int.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER));
        /* Services nameLength。没写 Services 时返回 0，表示不按 nameLength 限制。 */
        modelNameLength = down(linker, "iec_model_name_length", MethodType.methodType(short.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_SHORT, CLinker.C_POINTER));
        /* ConfLNs fixPrefix / fixLnInst。没写 ConfLNs 时返回 0。 */
        modelConfLnFixPrefix = down(linker, "iec_model_conf_ln_fix_prefix", MethodType.methodType(int.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER));
        /* 读 ConfLNs fixLnInst。 */
        modelConfLnFixInst = down(linker, "iec_model_conf_ln_fix_inst", MethodType.methodType(int.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER));
        /* SMVSettings samplesPerSec / pdcTimeStamp / synchSrcId。没写 SMVSettings 时返回 0。 */
        modelSvSamplesPerSec = down(linker, "iec_model_sv_samples_per_sec", MethodType.methodType(int.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER));
        /* 读 SMVSettings pdcTimeStamp。 */
        modelSvPdcTimestamp = down(linker, "iec_model_sv_pdc_timestamp", MethodType.methodType(int.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER));
        /* 读 SMVSettings synchSrcId。 */
        modelSvSynchSrcId = down(linker, "iec_model_sv_synch_src_id", MethodType.methodType(int.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER));
        /* SMVSettings 采样率条数。没写时返回 0。 */
        modelSvRateCount = down(linker, "iec_model_sv_rate_count", MethodType.methodType(int.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER));
        /* 第 index 条采样率。kind 写出 0 SmpRate、1 SamplesPerSec、2 SecPerSamples，可空。越界失败。 */
        modelSvRateAt = down(linker, "iec_model_sv_rate_at", MethodType.methodType(int.class, MemoryAddress.class, int.class, MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER));
        /* SCL *Settings。kind 见 IEC_CBSET_*。返回 IEC_CBSET_DYN/CONF/FIX。 没写对应 Settings 返回 -1，此时 MMS 仍按使能锁定。空模型或 kind 非法返回 -1。 */
        modelCbSetting = down(linker, "iec_model_cb_setting", MethodType.methodType(int.class, MemoryAddress.class, int.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT));
        /* ConnectedAP 第一条 PhysConn。各缓冲可空；没写过则写出空串。缓冲不够失败，不截断。 */
        modelPhysconn = down(linker, "iec_model_physconn", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, long.class, MemoryAddress.class, long.class, MemoryAddress.class, long.class, MemoryAddress.class, long.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_LONG_LONG, CLinker.C_POINTER, CLinker.C_LONG_LONG, CLinker.C_POINTER, CLinker.C_LONG_LONG, CLinker.C_POINTER, CLinker.C_LONG_LONG));
        /* 第 index 个报告实例的 ClientLN，每行 iedName/ldInst/LN。没写则空串。缓冲不够失败。 */
        reportClients = down(linker, "iec_report_clients", MethodType.methodType(int.class, MemoryAddress.class, int.class, MemoryAddress.class, long.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT, CLinker.C_POINTER, CLinker.C_LONG_LONG));
        /* 第 index 个 GoCB / SvCB 的 IEDName，每行一个订阅 IED。没写则空串。同一控制块里名字和 apRef 不能重复。 */
        gooseIedNames = down(linker, "iec_goose_ied_names", MethodType.methodType(int.class, MemoryAddress.class, int.class, MemoryAddress.class, long.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT, CLinker.C_POINTER, CLinker.C_LONG_LONG));
        /* 读该 SvCB 的 IEDName，每行一个订阅 IED。 */
        svIedNames = down(linker, "iec_sv_ied_names", MethodType.methodType(int.class, MemoryAddress.class, int.class, MemoryAddress.class, long.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT, CLinker.C_POINTER, CLinker.C_LONG_LONG));
        /* SampledValueControl/IEDName 订阅方个数。 */
        svSubCount = down(linker, "iec_sv_sub_count", MethodType.methodType(int.class, MemoryAddress.class, int.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT));
        /* 第 i 个订阅 IED 名。缓冲不够失败，不截断。 */
        svSubAt = down(linker, "iec_sv_sub_at", MethodType.methodType(int.class, MemoryAddress.class, int.class, int.class, MemoryAddress.class, long.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT, CLinker.C_INT, CLinker.C_POINTER, CLinker.C_LONG_LONG));
        /* 生效的通讯版本，见 IEC_EDITION_*（1=Ed1，2=Ed2，21=Ed2.1，22=Ed2.2=最新）。 装 SCL 时由根元素 version/revision/release 推断；缺 schema 默认最新档；也可事后覆盖。 */
        modelSclEdition = down(linker, "iec_model_scl_edition", MethodType.methodType(int.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER));
        /* 读当前模型通讯档数值。 */
        modelEdition = down(linker, "iec_model_edition", MethodType.methodType(int.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER));
        /* 短名 Ed1 / Ed2 / Ed2.1 / Ed2.2 / compat。不要释放。 */
        modelEditionName = down(linker, "iec_model_edition_name", MethodType.methodType(MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_POINTER, CLinker.C_POINTER));
        /* 按 IEC_EDITION_* 或短名覆盖通讯行为。装模型后仍可改。 */
        modelSetEdition = down(linker, "iec_model_set_edition", MethodType.methodType(int.class, MemoryAddress.class, int.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT));
        /* 给空模型指定通讯档；装 SCL 后以 SCL 为准。 */
        modelSetEditionName = down(linker, "iec_model_set_edition_name", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER));
        /* 当前模型版本档是否具备 feat。compat 视为全开。 */
        modelEditionHas = down(linker, "iec_model_edition_has", MethodType.methodType(int.class, MemoryAddress.class, int.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT));
        /* SCL 根上的 schema：如 2007 / B / 4。与 Header 文档版本不是一回事。可空串。 */
        modelSclNsVersion = down(linker, "iec_model_scl_ns_version", MethodType.methodType(MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_POINTER, CLinker.C_POINTER));
        /* 读 SCL 根元素 revision。 */
        modelSclNsRevision = down(linker, "iec_model_scl_ns_revision", MethodType.methodType(MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_POINTER, CLinker.C_POINTER));
        /* 读 SCL 根元素 release。 */
        modelSclNsRelease = down(linker, "iec_model_scl_ns_release", MethodType.methodType(MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_POINTER, CLinker.C_POINTER));
        /* Header 文档标识（工程文件版本），不是 SCL schema。可空串。 */
        modelSclVersion = down(linker, "iec_model_scl_version", MethodType.methodType(MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_POINTER, CLinker.C_POINTER));
        /* 读 Header revision。 */
        modelSclRevision = down(linker, "iec_model_scl_revision", MethodType.methodType(MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_POINTER, CLinker.C_POINTER));
        /* 读 Header release。 */
        modelSclRelease = down(linker, "iec_model_scl_release", MethodType.methodType(MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_POINTER, CLinker.C_POINTER));
        /* Header@id。没装 SCL 时为空串。 */
        modelHeaderId = down(linker, "iec_model_header_id", MethodType.methodType(MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_POINTER, CLinker.C_POINTER));
        /* MMS Identify 三字符串。空指针这一项不改。未设置时用 iec61850 / libiec61850 / 库版本。 vendor/mdl/revision 最长 255；超长返回 IEC_ERR_ARG，不截断。 */
        modelSetIdentify = down(linker, "iec_model_set_identify", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER));
        /* 数据变化时回调。fn 为 NULL 表示取消；user 原样传给回调。 */
        modelSetDataHook = down(linker, "iec_model_set_data_hook", MethodType.methodType(void.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.ofVoid(CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER));
        /* 读节点短名。 */
        nodeName = down(linker, "iec_node_name", MethodType.methodType(MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_POINTER, CLinker.C_POINTER));
        /* 读节点数据种类。 */
        nodeKind = down(linker, "iec_node_kind", MethodType.methodType(int.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER));
        /* 叶子宽度：整数/无符号为 SCL 位数（8/16/24/32/64），FLOAT64 为 64，位串为位数。空节点 0。 */
        nodeBitLen = down(linker, "iec_node_bit_len", MethodType.methodType(int.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER));
        /* 可见字符串/Unicode 最大字节数（VisString64 为 64，Currency 为 3）。空节点 0。 */
        nodeVisMax = down(linker, "iec_node_vis_max", MethodType.methodType(int.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER));
        /* 八位组最大字节数（Octet64 为 64）。不是八位组或空节点 0。 MAC、EntryID、Octet6 的 MMS 写入必须刚好这个长度。 */
        nodeOctetMax = down(linker, "iec_node_octet_max", MethodType.methodType(int.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER));
        /* 读节点功能约束。 */
        nodeFc = down(linker, "iec_node_fc", MethodType.methodType(MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_POINTER, CLinker.C_POINTER));
        /* 第一个子节点。 */
        nodeChild = down(linker, "iec_node_child", MethodType.methodType(MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_POINTER, CLinker.C_POINTER));
        /* 直接子节点个数。结构、数组、逻辑节点都适用；空节点 0。 */
        nodeChildCount = down(linker, "iec_node_child_count", MethodType.methodType(int.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER));
        /* 第 index 个直接子节点，从 0 起。越界或空返回 NULL。数组元素名为 "0"、"1"… */
        nodeChildAt = down(linker, "iec_node_child_at", MethodType.methodType(MemoryAddress.class, MemoryAddress.class, int.class), FunctionDescriptor.of(CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_INT));
        /* 按短名找直接子节点。只比这一层，不走路经。找不到或参数空返回 NULL。 */
        nodeChildNamed = down(linker, "iec_node_child_named", MethodType.methodType(MemoryAddress.class, MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER));
        /* 下一个兄弟节点。 */
        nodeNext = down(linker, "iec_node_next", MethodType.methodType(MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_POINTER, CLinker.C_POINTER));
        /* 父节点。 */
        nodeParent = down(linker, "iec_node_parent", MethodType.methodType(MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_POINTER, CLinker.C_POINTER));
        /* 拼出 domain/LN.DO.DA，与 iec_model_find 互逆。dst 写出引用；缓冲不够返回 IEC_ERR_ARG。 */
        nodeObjRef = down(linker, "iec_node_obj_ref", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, long.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_LONG_LONG));
        /* 拼出 LN$FC$DO$DA，给 MMS 对象名。缓冲不够或没有功能约束返回 IEC_ERR_ARG。 */
        nodeMmsItem = down(linker, "iec_node_mms_item", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, long.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_LONG_LONG));
        /* 写有符号整数叶子。 */
        nodeSetInt = down(linker, "iec_node_set_int", MethodType.methodType(int.class, MemoryAddress.class, int.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT));
        /* 读有符号整数叶子。 */
        nodeGetInt = down(linker, "iec_node_get_int", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER));
        /* INT64。非 64 位叶子时，值必须落在 int32 范围内。 */
        nodeSetInt64 = down(linker, "iec_node_set_int64", MethodType.methodType(int.class, MemoryAddress.class, long.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_LONG_LONG));
        /* 读 64 位有符号整数叶子。 */
        nodeGetInt64 = down(linker, "iec_node_get_int64", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER));
        /* INT128。be 为 16 字节大端二进制补码。非 128 位叶子返回 IEC_ERR_TYPE。 */
        nodeSetInt128 = down(linker, "iec_node_set_int128", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER));
        /* 读 INT128 叶子；非 128 位返回 IEC_ERR_TYPE。 */
        nodeGetInt128 = down(linker, "iec_node_get_int128", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER));
        /* 无符号整数。定值写进当前激活组。 */
        nodeSetUint = down(linker, "iec_node_set_uint", MethodType.methodType(int.class, MemoryAddress.class, int.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT));
        /* 读无符号整数叶子。 */
        nodeGetUint = down(linker, "iec_node_get_uint", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER));
        /* INT64U。非 64 位叶子时，值必须落在 uint32 范围内。 */
        nodeSetUint64 = down(linker, "iec_node_set_uint64", MethodType.methodType(int.class, MemoryAddress.class, long.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_LONG_LONG));
        /* 读 64 位无符号整数叶子。 */
        nodeGetUint64 = down(linker, "iec_node_get_uint64", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER));
        /* INT128U。be 为 16 字节无符号大端。非 128 位叶子返回 IEC_ERR_TYPE。 */
        nodeSetUint128 = down(linker, "iec_node_set_uint128", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER));
        /* 读 INT128U 叶子；非 128 位返回 IEC_ERR_TYPE。 */
        nodeGetUint128 = down(linker, "iec_node_get_uint128", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER));
        /* FLOAT64。非 64 位叶子时按 float 存。 */
        nodeSetDouble = down(linker, "iec_node_set_double", MethodType.methodType(int.class, MemoryAddress.class, double.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_DOUBLE));
        /* 读 FLOAT64 叶子。 */
        nodeGetDouble = down(linker, "iec_node_get_double", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER));
        /* 位串。bit 0 是第一个发出去的位。品质和双点位置用这个接口。 */
        nodeSetBitstr = down(linker, "iec_node_set_bitstr", MethodType.methodType(int.class, MemoryAddress.class, int.class, int.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT, CLinker.C_INT));
        /* 读位串叶子。 */
        nodeGetBitstr = down(linker, "iec_node_get_bitstr", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER));
        /* 任意长度位串。bytes 的 bit0 在第一字节最高位。最长 8192 位。超过 32 位须用这对接口。 */
        nodeSetBitstrBytes = down(linker, "iec_node_set_bitstr_bytes", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, int.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_INT));
        /* 读任意长度位串到字节缓冲。 */
        nodeGetBitstrBytes = down(linker, "iec_node_get_bitstr_bytes", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, long.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_LONG_LONG, CLinker.C_POINTER));
        /* 可见字符串或 Unicode255。text 复制进模型 arena。 */
        nodeSetVis = down(linker, "iec_node_set_vis", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER));
        /* 读可见字符串叶子。 */
        nodeVis = down(linker, "iec_node_vis", MethodType.methodType(MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_POINTER, CLinker.C_POINTER));
        /* 八位组叶子（OctetN、orIdent、Owner）。n 是写入字节数；读时 out_n 可空。本地写入不强制 MAC/EntryID/Octet6 定长。 */
        nodeSetOctet = down(linker, "iec_node_set_octet", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, long.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_LONG_LONG));
        /* 读八位组叶子。 */
        nodeGetOctet = down(linker, "iec_node_get_octet", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, long.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_LONG_LONG, CLinker.C_POINTER));
        /* UTC 时间叶子（Timestamp / EntryTime）。内部 8 字节布局同 iec_time_from_unix；EntryTime 上 MMS 用 BinaryTime。 */
        nodeSetUtc = down(linker, "iec_node_set_utc", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER));
        /* 读 UTC 或 BinaryTime 叶子。 */
        nodeGetUtc = down(linker, "iec_node_get_utc", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER));
        /* 写/读品质。quality 是 13 位；会同步同级名为 q 的位串。 */
        nodeSetQuality = down(linker, "iec_node_set_quality", MethodType.methodType(int.class, MemoryAddress.class, short.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_SHORT));
        /* 读 13 位品质。 */
        nodeGetQuality = down(linker, "iec_node_get_quality", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER));
        /* 置或清品质位。mask 如 IEC_Q_TEST；on 非 0 置位，0 清位。 */
        nodeSetQbit = down(linker, "iec_node_set_qbit", MethodType.methodType(int.class, MemoryAddress.class, short.class, int.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_SHORT, CLinker.C_INT));
        /* 取代。enabled 非 0 时 get_* 返回取代值；quality 写入取代品质。 */
        nodeSubstituteBool = down(linker, "iec_node_substitute_bool", MethodType.methodType(int.class, MemoryAddress.class, int.class, int.class, short.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT, CLinker.C_INT, CLinker.C_SHORT));
        /* 打开或关闭整数取代。 */
        nodeSubstituteInt = down(linker, "iec_node_substitute_int", MethodType.methodType(int.class, MemoryAddress.class, int.class, int.class, short.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT, CLinker.C_INT, CLinker.C_SHORT));
        /* 打开或关闭浮点取代。 */
        nodeSubstituteFloat = down(linker, "iec_node_substitute_float", MethodType.methodType(int.class, MemoryAddress.class, int.class, float.class, short.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT, CLinker.C_FLOAT, CLinker.C_SHORT));
        /* 打开或关闭可见字符串取代。 */
        nodeSubstituteVis = down(linker, "iec_node_substitute_vis", MethodType.methodType(int.class, MemoryAddress.class, int.class, MemoryAddress.class, short.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT, CLinker.C_POINTER, CLinker.C_SHORT));
        /* 打开或关闭无符号取代。 */
        nodeSubstituteUint = down(linker, "iec_node_substitute_uint", MethodType.methodType(int.class, MemoryAddress.class, int.class, int.class, short.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT, CLinker.C_INT, CLinker.C_SHORT));
        /* 用 Timestamp/EntryTime 取代时间叶子；get_utc 与 MMS 读走取代值。 */
        nodeSubstituteUtc = down(linker, "iec_node_substitute_utc", MethodType.methodType(int.class, MemoryAddress.class, int.class, MemoryAddress.class, short.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT, CLinker.C_POINTER, CLinker.C_SHORT));
        /* 用 INT64 取代整数叶子；get_int64 与 MMS 读走取代值。 */
        nodeSubstituteInt64 = down(linker, "iec_node_substitute_int64", MethodType.methodType(int.class, MemoryAddress.class, int.class, long.class, short.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT, CLinker.C_LONG_LONG, CLinker.C_SHORT));
        /* INT128 取代。be 为 16 字节大端补码。非 128 位叶子返回 IEC_ERR_TYPE。 */
        nodeSubstituteInt128 = down(linker, "iec_node_substitute_int128", MethodType.methodType(int.class, MemoryAddress.class, int.class, MemoryAddress.class, short.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT, CLinker.C_POINTER, CLinker.C_SHORT));
        /* 用 INT64U 取代无符号叶子；get_uint64 与 MMS 读走取代值。 */
        nodeSubstituteUint64 = down(linker, "iec_node_substitute_uint64", MethodType.methodType(int.class, MemoryAddress.class, int.class, long.class, short.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT, CLinker.C_LONG_LONG, CLinker.C_SHORT));
        /* INT128U 取代。be 为 16 字节无符号大端。非 128 位叶子返回 IEC_ERR_TYPE。 */
        nodeSubstituteUint128 = down(linker, "iec_node_substitute_uint128", MethodType.methodType(int.class, MemoryAddress.class, int.class, MemoryAddress.class, short.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT, CLinker.C_POINTER, CLinker.C_SHORT));
        /* 用 FLOAT64 取代浮点叶子；get_double 与 MMS 读走取代值。 */
        nodeSubstituteDouble = down(linker, "iec_node_substitute_double", MethodType.methodType(int.class, MemoryAddress.class, int.class, double.class, short.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT, CLinker.C_DOUBLE, CLinker.C_SHORT));
        /* 用八位组取代 OctetN 叶子；get_octet 与 MMS 读走取代值。 */
        nodeSubstituteOctet = down(linker, "iec_node_substitute_octet", MethodType.methodType(int.class, MemoryAddress.class, int.class, MemoryAddress.class, long.class, short.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT, CLinker.C_POINTER, CLinker.C_LONG_LONG, CLinker.C_SHORT));
        /* 用位串取代 Dbpos/Check/品质叶子；get_bitstr 与 MMS 读走取代值。 */
        nodeSubstituteBitstr = down(linker, "iec_node_substitute_bitstr", MethodType.methodType(int.class, MemoryAddress.class, int.class, int.class, int.class, short.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT, CLinker.C_INT, CLinker.C_INT, CLinker.C_SHORT));
        /* 任意长度位串取代。bytes 排法同 iec_node_set_bitstr_bytes。 */
        nodeSubstituteBitstrBytes = down(linker, "iec_node_substitute_bitstr_bytes", MethodType.methodType(int.class, MemoryAddress.class, int.class, MemoryAddress.class, int.class, short.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT, CLinker.C_SHORT));
        /* 用 Unicode 取代 UTF-8 叶子；get vis 与 MMS 读走取代值。 */
        nodeSubstituteUtf8 = down(linker, "iec_node_substitute_utf8", MethodType.methodType(int.class, MemoryAddress.class, int.class, MemoryAddress.class, short.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT, CLinker.C_POINTER, CLinker.C_SHORT));
        /* DAI、SDI 或模板 DA/BDA 的 sAddr。没写过返回空串。不要释放。 */
        nodeSaddr = down(linker, "iec_node_saddr", MethodType.methodType(MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_POINTER, CLinker.C_POINTER));
        /* 该节点或其祖先数据对象是否标了 SCL transient。空节点返回 0。 */
        nodeTransient = down(linker, "iec_node_transient", MethodType.methodType(int.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER));
        /* GOOSE/SV 仿真。enable 非 0 后以太网 reserved1 最低位和 GOOSE simulation 为真。 */
        modelSetSim = down(linker, "iec_model_set_sim", MethodType.methodType(void.class, MemoryAddress.class, int.class), FunctionDescriptor.ofVoid(CLinker.C_POINTER, CLinker.C_INT));
        /* 读当前仿真开关（未考虑版本是否允许）。 */
        modelSim = down(linker, "iec_model_sim", MethodType.methodType(int.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER));
        /* Ed2 仿真是否真正生效（版本允许且已打开）。Ed1 恒为 0。 */
        modelSimActive = down(linker, "iec_model_sim_active", MethodType.methodType(int.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER));
        /* Ed2 订阅监视：按 SCL 里已有的 GoCBRef/SvCBRef 填写 St/SimSt/LastStNum/ConfRevNum。 */
        watchRefresh = down(linker, "iec_watch_refresh", MethodType.methodType(void.class, MemoryAddress.class), FunctionDescriptor.ofVoid(CLinker.C_POINTER));
        /* 安装控制挂钩；真正 Operate 时回调 fn。 */
        controlSetHandler = down(linker, "iec_control_set_handler", MethodType.methodType(void.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.ofVoid(CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER));
        /* Select。对象带 stSeld 时置真；取消、超时或 operate-once 执行成功后清假。 SCL Services 没开 ReadWrite 时返回 IEC_ERR_STATE。没写 Services 时开放。 */
        controlSelect = down(linker, "iec_control_select", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, int.class, int.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_INT, CLinker.C_INT, CLinker.C_POINTER));
        /* SelectWithValue：先选择再记下 ctlVal、ctlNum、Test 和 origin。随后 Operate 这些参数必须一致。 orCat 须为 0～8；orIdent 最长 64，超出失败。SCL Services 没开 ReadWrite 时返回 IEC_ERR_STATE。 */
        controlSelectValue = down(linker, "iec_control_select_value", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER));
        /* Operate：执行控制命令并改过程状态。 */
        controlOperate = down(linker, "iec_control_operate", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER));
        /* Cancel。SCL Services 没开 ReadWrite 时返回 IEC_ERR_STATE。没写 Services 时开放。 */
        controlCancel = down(linker, "iec_control_cancel", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, int.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_INT, CLinker.C_POINTER));
        /* 带完整控制参数的 Cancel。SBOw 或挂起的 Operate 之后，ctlVal/ctlNum/Test/origin 必须一致。 SCL Services 没开 ReadWrite 时返回 IEC_ERR_STATE。没写 Services 时开放。 */
        controlCancelCmd = down(linker, "iec_control_cancel_cmd", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER));
        /* 清过期选择、脉冲和 operTimeout。sboTimeout 到点后解除选择并记下 LastApplError Time-limit-over。 */
        controlTick = down(linker, "iec_control_tick", MethodType.methodType(void.class, MemoryAddress.class, int.class), FunctionDescriptor.ofVoid(CLinker.C_POINTER, CLinker.C_INT));
        /* 读出最近一次服务跟踪。没有记过时 service 为 IEC_TRK_NONE。 */
        trkLast = down(linker, "iec_trk_last", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER));
        /* 逻辑设备 LLN0.Beh.stVal，见 IEC_BEH_*。domain 可空（用第一个 LD）。缺省 1（on）。 */
        modelLdBeh = down(linker, "iec_model_ld_beh", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER));
        /* 逻辑设备 LLN0.Mod.stVal。缺省与 Beh 相同规则，找不到返回 1。 */
        modelLdMod = down(linker, "iec_model_ld_mod", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER));
        /* LLN0.Loc.stVal：1 就地，0 远方。缺省 0。就地时拒绝远方控制。 */
        modelLdLoc = down(linker, "iec_model_ld_loc", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER));
        /* LLN0.Health.stVal，见 IEC_HEALTH_*。缺省 Ok。Alarm 拒绝控制。 */
        modelLdHealth = down(linker, "iec_model_ld_health", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER));
        /* 切换激活定值组，sg 从 1 起。 */
        sgSelectActive = down(linker, "iec_sg_select_active", MethodType.methodType(int.class, MemoryAddress.class, int.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT));
        /* 选择编辑定值组。 */
        sgSelectEdit = down(linker, "iec_sg_select_edit", MethodType.methodType(int.class, MemoryAddress.class, int.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT));
        /* 写编辑组布尔定值。 */
        sgSetBool = down(linker, "iec_sg_set_bool", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, int.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_INT));
        /* 写编辑组整数定值。 */
        sgSetInt = down(linker, "iec_sg_set_int", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, int.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_INT));
        /* 写编辑组浮点定值。 */
        sgSetFloat = down(linker, "iec_sg_set_float", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, float.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_FLOAT));
        /* 写编辑组可见字符串定值。 */
        sgSetVis = down(linker, "iec_sg_set_vis", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER));
        /* 写编辑组无符号定值。 */
        sgSetUint = down(linker, "iec_sg_set_uint", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, int.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_INT));
        /* 写编辑组 INT64 定值。 */
        sgSetInt64 = down(linker, "iec_sg_set_int64", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, long.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_LONG_LONG));
        /* 写编辑组 INT64U 定值。 */
        sgSetUint64 = down(linker, "iec_sg_set_uint64", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, long.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_LONG_LONG));
        /* 写编辑组 FLOAT64 定值。 */
        sgSetDouble = down(linker, "iec_sg_set_double", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, double.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_DOUBLE));
        /* 写编辑组 Unicode 定值。 */
        sgSetUtf8 = down(linker, "iec_sg_set_utf8", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER));
        /* 写编辑组时间定值。 */
        sgSetUtc = down(linker, "iec_sg_set_utc", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER));
        /* 写编辑组八位组定值。 */
        sgSetOctet = down(linker, "iec_sg_set_octet", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, long.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_LONG_LONG));
        /* INT128 定值。be 为 16 字节大端补码。非 128 位叶子返回 IEC_ERR_TYPE。 */
        sgSetInt128 = down(linker, "iec_sg_set_int128", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER));
        /* INT128U 定值。be 为 16 字节无符号大端。非 128 位叶子返回 IEC_ERR_TYPE。 */
        sgSetUint128 = down(linker, "iec_sg_set_uint128", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER));
        /* 位串定值（Check、Dbpos 等）。bit_len 须与 SCL 宽度一致。 */
        sgSetBitstr = down(linker, "iec_sg_set_bitstr", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, int.class, int.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_INT, CLinker.C_INT));
        /* 任意长度位串定值。 */
        sgSetBitstrBytes = down(linker, "iec_sg_set_bitstr_bytes", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, int.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_INT));
        /* 确认编辑组，写入各定值。 */
        sgConfirm = down(linker, "iec_sg_confirm", MethodType.methodType(int.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER));
        /* 读激活组布尔定值。 */
        sgGetBool = down(linker, "iec_sg_get_bool", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER));
        /* 读激活组整数定值。 */
        sgGetInt = down(linker, "iec_sg_get_int", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER));
        /* 读激活组浮点定值。 */
        sgGetFloat = down(linker, "iec_sg_get_float", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER));
        /* 读激活组可见字符串定值。 */
        sgGetVis = down(linker, "iec_sg_get_vis", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, long.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_LONG_LONG));
        /* 读激活组无符号定值。 */
        sgGetUint = down(linker, "iec_sg_get_uint", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER));
        /* 读激活组 INT64 定值。 */
        sgGetInt64 = down(linker, "iec_sg_get_int64", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER));
        /* 读激活组 INT64U 定值。 */
        sgGetUint64 = down(linker, "iec_sg_get_uint64", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER));
        /* 读激活组 FLOAT64 定值。 */
        sgGetDouble = down(linker, "iec_sg_get_double", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER));
        /* 读激活组 Unicode 定值。 */
        sgGetUtf8 = down(linker, "iec_sg_get_utf8", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, long.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_LONG_LONG));
        /* 读激活组时间定值。 */
        sgGetUtc = down(linker, "iec_sg_get_utc", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER));
        /* 读激活组八位组定值。 */
        sgGetOctet = down(linker, "iec_sg_get_octet", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, long.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_LONG_LONG, CLinker.C_POINTER));
        /* 读激活组 INT128 定值。 */
        sgGetInt128 = down(linker, "iec_sg_get_int128", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER));
        /* 读激活组 INT128U 定值。 */
        sgGetUint128 = down(linker, "iec_sg_get_uint128", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER));
        /* 读激活组位串定值。 */
        sgGetBitstr = down(linker, "iec_sg_get_bitstr", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER));
        /* 读当前激活组的任意长度位串定值。 */
        sgGetBitstrBytes = down(linker, "iec_sg_get_bitstr_bytes", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, long.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_LONG_LONG, CLinker.C_POINTER));
        /* 当前激活组号 ActSG。没开 GetCBValues 返回 0。没写 Services 时开放。 */
        sgActive = down(linker, "iec_sg_active", MethodType.methodType(int.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER));
        /* 当前编辑组号 EditSG。0 表示没有选择编辑组。没开 GetCBValues 返回 0。 */
        sgEdit = down(linker, "iec_sg_edit", MethodType.methodType(int.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER));
        /* 读定值组个数 NumOfSG。 */
        sgCount = down(linker, "iec_sg_count", MethodType.methodType(int.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER));
        /* 最近一次切换激活组的时刻 LActTm。没开 GetCBValues 返回 IEC_ERR_STATE。 */
        sgLastAct = down(linker, "iec_sg_last_act", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER));
        /* Ed2.1：预留 SGCB。seconds>0 为秒数，<=0 释放。秒数换成毫秒不能超过 32 位无符号。 */
        sgReserve = down(linker, "iec_sg_reserve", MethodType.methodType(int.class, MemoryAddress.class, int.class, int.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT, CLinker.C_INT));
        /* SGCB.ResvTms 剩余秒。未预留或没有该属性时为 0。没开 GetCBValues 返回 0。 */
        sgResvTms = down(linker, "iec_sg_resv_tms", MethodType.methodType(int.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER));
        /* 预留 SGCB 的客户端编号。未预留为 0。没开 GetCBValues 返回 0。 */
        sgResvOwner = down(linker, "iec_sg_resv_owner", MethodType.methodType(int.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER));
        /* 非 0 表示 BRCB。没开 GetCBValues 返回 0。 */
        reportBuffered = down(linker, "iec_report_buffered", MethodType.methodType(int.class, MemoryAddress.class, int.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT));
        /* enabled 非 0 使能；client_id 记下是谁使能的。URCB 停用后放开预留。BRCB 停用后若 ResvTms 或组态独占仍有效，预留保留。 */
        reportEnable = down(linker, "iec_report_enable", MethodType.methodType(int.class, MemoryAddress.class, int.class, int.class, int.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT, CLinker.C_INT, CLinker.C_INT));
        /* RptEnabled/ClientLN 个数。没有预配置客户端时为 0。 */
        reportClientCount = down(linker, "iec_report_client_count", MethodType.methodType(int.class, MemoryAddress.class, int.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT));
        /* 第 i 个 ClientLN，写成 ied/ld/ln。缓冲不够失败，不截断。 */
        reportClientAt = down(linker, "iec_report_client_at", MethodType.methodType(int.class, MemoryAddress.class, int.class, int.class, MemoryAddress.class, long.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT, CLinker.C_INT, CLinker.C_POINTER, CLinker.C_LONG_LONG));
        /* Ed2：组态独占预留。exclusive 非 0 时 ResvTms 读为 -1，主站不能改预留、RptEna、组态、总召唤、PurgeBuf 或 EntryID。报告使能中不能改；改了 ConfRev 加一。关掉独占时清预留。 */
        reportSetResvExcl = down(linker, "iec_report_set_resv_excl", MethodType.methodType(int.class, MemoryAddress.class, int.class, int.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT, CLinker.C_INT));
        /* max_bytes 是一条分段报告的内容上限。0 用缺省 900。一个成员超上限时仍整段发出。 */
        reportSetSegmentMax = down(linker, "iec_report_set_segment_max", MethodType.methodType(int.class, MemoryAddress.class, int.class, int.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT, CLinker.C_INT));
        /* 总召唤。没使能或 TrgOps 没开 GI 时返回 IEC_ERR_STATE。SCL Services 没开报告时同样失败。 */
        reportGi = down(linker, "iec_report_gi", MethodType.methodType(int.class, MemoryAddress.class, int.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT));
        /* 缓冲里还没取走的条数。没开 GetCBValues 返回 0。 */
        reportBufferedCount = down(linker, "iec_report_buffered_count", MethodType.methodType(int.class, MemoryAddress.class, int.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT));
        /* 该报告实例的缓冲槽数。BRCB 为 1024；URCB 为 1。越界返回 0。没开 GetCBValues 返回 0。 */
        reportBufCap = down(linker, "iec_report_buf_cap", MethodType.methodType(int.class, MemoryAddress.class, int.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT));
        /* 关掉报告缓冲等待窗口，并按完整性周期发出全数据报告。now_ms 是单调毫秒。 */
        reportTick = down(linker, "iec_report_tick", MethodType.methodType(void.class, MemoryAddress.class, int.class), FunctionDescriptor.ofVoid(CLinker.C_POINTER, CLinker.C_INT));
        /* 取出一条报告编码。dst/cap 是调用方缓冲区；out_len 写实际长度，可空。 */
        reportEncode = down(linker, "iec_report_encode", MethodType.methodType(int.class, MemoryAddress.class, int.class, MemoryAddress.class, long.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT, CLinker.C_POINTER, CLinker.C_LONG_LONG, CLinker.C_POINTER));
        /* 同上，再套进 MMS 信息报告。变量表名是 RPT。 */
        reportEncodeMms = down(linker, "iec_report_encode_mms", MethodType.methodType(int.class, MemoryAddress.class, int.class, MemoryAddress.class, long.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT, CLinker.C_POINTER, CLinker.C_LONG_LONG, CLinker.C_POINTER));
        /* 最旧一条的 8 字节 EntryID 写入 id，不取出缓冲。 */
        reportHeadEntry = down(linker, "iec_report_head_entry", MethodType.methodType(int.class, MemoryAddress.class, int.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT, CLinker.C_POINTER));
        /* 丢掉条目标识不大于 id 的已缓存报告。MMS 写 EntryID 时报告必须已停用。 */
        reportSync = down(linker, "iec_report_sync", MethodType.methodType(int.class, MemoryAddress.class, int.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT, CLinker.C_POINTER));
        /* 清空这个报告实例的缓冲。MMS 写 PurgeBuf 时报告必须已停用。 */
        reportPurge = down(linker, "iec_report_purge", MethodType.methodType(int.class, MemoryAddress.class, int.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT));
        /* 解开收到的报告报文（可带 MMS 外壳或仅报告结构）。写出报告标识、可选字段、分段序号等；data 写成员数据。 */
        reportParse = down(linker, "iec_report_parse", MethodType.methodType(int.class, MemoryAddress.class, long.class, MemoryAddress.class, MemoryAddress.class, long.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_LONG_LONG, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_LONG_LONG, CLinker.C_POINTER));
        /* 报告包含位，bit0 是数据集第 0 个成员。IecRptPdu.inclusion 只保留前 32 位，成员更多时用本函数。 bits 写出打包位；cap 字节容量；nbits 写出位数，可空。 */
        reportInclusion = down(linker, "iec_report_inclusion", MethodType.methodType(int.class, MemoryAddress.class, long.class, MemoryAddress.class, long.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_LONG_LONG, CLinker.C_POINTER, CLinker.C_LONG_LONG, CLinker.C_POINTER));
        /* 各成员 ReasonCode（IEC_TRG_*）。IecRptPdu.reason 只保留前 64 个成员。 reason 每成员 1 字节；cap 容量；nmem 写出成员数，可空。 */
        reportReason = down(linker, "iec_report_reason", MethodType.methodType(int.class, MemoryAddress.class, long.class, MemoryAddress.class, long.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_LONG_LONG, CLinker.C_POINTER, CLinker.C_LONG_LONG, CLinker.C_POINTER));
        /* 把分段报告拼进调用方缓冲。第一段前把 acc 清零。 */
        reportReasm = down(linker, "iec_report_reasm", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, long.class, MemoryAddress.class, MemoryAddress.class, long.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_LONG_LONG, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_LONG_LONG));
        /* GOOSE，以太网类型 IEC_ETH_GOOSE（0x88B8）。钩子收到的是完整以太网帧。 */
        gooseSetHook = down(linker, "iec_goose_set_hook", MethodType.methodType(void.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.ofVoid(CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER));
        /* 按心跳间隔推进 GOOSE 重传。 */
        gooseTick = down(linker, "iec_goose_tick", MethodType.methodType(void.class, MemoryAddress.class, int.class), FunctionDescriptor.ofVoid(CLinker.C_POINTER, CLinker.C_INT));
        /* 装置侧打开或关闭 GOOSE 发布（与主站写该控制块使能同一套状态）。 */
        gooseEnable = down(linker, "iec_goose_enable", MethodType.methodType(int.class, MemoryAddress.class, int.class, int.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT, CLinker.C_INT));
        /* GSEControl/IEDName 订阅方个数。 */
        gooseSubCount = down(linker, "iec_goose_sub_count", MethodType.methodType(int.class, MemoryAddress.class, int.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT));
        /* 第 i 个订阅 IED 名。缓冲不够失败，不截断。 */
        gooseSubAt = down(linker, "iec_goose_sub_at", MethodType.methodType(int.class, MemoryAddress.class, int.class, int.class, MemoryAddress.class, long.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT, CLinker.C_INT, CLinker.C_POINTER, CLinker.C_LONG_LONG));
        /* 设置 GOOSE 62351-6 密钥。alg 见 IEC_SEC_*；alg 为 0 关闭。key_id 不能是 0。 打开后发布帧带扩展，decode/apply 校验 MAC。IEC_SEC_AES_GCM_128 同时加密 APDU。 未设置时无签名帧行为不变。 */
        gooseSetSec = down(linker, "iec_goose_set_sec", MethodType.methodType(int.class, MemoryAddress.class, int.class, MemoryAddress.class, long.class, int.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT, CLinker.C_POINTER, CLinker.C_LONG_LONG, CLinker.C_INT));
        /* 登记 GOOSE 62351-6 下一把密钥。参数与 iec_goose_set_sec 相同。alg 为 0 清除下一把。 */
        gooseSetSecNext = down(linker, "iec_goose_set_sec_next", MethodType.methodType(int.class, MemoryAddress.class, int.class, MemoryAddress.class, long.class, int.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT, CLinker.C_POINTER, CLinker.C_LONG_LONG, CLinker.C_INT));
        /* 解开 GOOSE 以太网帧：应用标识、状态序号、重传序号、首个布尔成员。 */
        gooseDecode = down(linker, "iec_goose_decode", MethodType.methodType(int.class, MemoryAddress.class, long.class, MemoryAddress.class, long.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_LONG_LONG, CLinker.C_POINTER, CLinker.C_LONG_LONG, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER));
        /* 取出 GOOSE allData（IEC_GOOSE_ALLDATA）。dst/cap 装成员 MMS Data；out_len 写长度，可空。 必选字段和 DatSet/goID 与 iec_goose_decode 同一套。allData 里每个成员必须是一条 MMS Data。 */
        gooseAlldata = down(linker, "iec_goose_alldata", MethodType.methodType(int.class, MemoryAddress.class, long.class, MemoryAddress.class, long.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_LONG_LONG, CLinker.C_POINTER, CLinker.C_LONG_LONG, CLinker.C_POINTER));
        /* 把 GOOSE allData 写进模型：按 goID 对数据集成员，再按 SCL Inputs/ExtRef 写本地节点。 DatSet 和 goID 不能空。写了 ClientServices 且没开 goose 时返回 IEC_ERR_STATE。 */
        gooseApply = down(linker, "iec_goose_apply", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, long.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_LONG_LONG));
        /* 订阅侧：该 GoCB 最近一帧仍在 timeAllowedtoLive 内。index 从 0 起，越界返回 0。 */
        gooseLive = down(linker, "iec_goose_live", MethodType.methodType(int.class, MemoryAddress.class, int.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT));
        /* 读 GoCB.DstAddress（PHYCOMADDR）。mac 必填；prio/vlan/appid 可空。 */
        goosePhyaddr = down(linker, "iec_goose_phyaddr", MethodType.methodType(int.class, MemoryAddress.class, int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER));
        /* 写 GoCB.DstAddress。目的 MAC 必须是组播；PRIORITY 0–7，VLAN-ID 0–4095；APPID 只能 0000–3FFF；正在发布时返回 IEC_ERR_STATE。APPID 和目的 MAC 都不能和其他 GOOSE/SV 控制块重复。 */
        gooseSetPhyaddr = down(linker, "iec_goose_set_phyaddr", MethodType.methodType(int.class, MemoryAddress.class, int.class, MemoryAddress.class, byte.class, short.class, short.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT, CLinker.C_POINTER, CLinker.C_CHAR, CLinker.C_SHORT, CLinker.C_SHORT));
        /* 取出采样值 ASDU 的 seqData（IEC_SV_SEQDATA）。dst/cap 装采样块；out_len 写长度，可空。 */
        svAlldata = down(linker, "iec_sv_alldata", MethodType.methodType(int.class, MemoryAddress.class, long.class, MemoryAddress.class, long.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_LONG_LONG, CLinker.C_POINTER, CLinker.C_LONG_LONG, CLinker.C_POINTER));
        /* 安装采样值发帧挂钩；钩子收到完整以太网帧（0x88BA）。 */
        svSetHook = down(linker, "iec_sv_set_hook", MethodType.methodType(void.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.ofVoid(CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER));
        /* enable 非 0 按 9-2LE 打包整数通道。正在发布时返回 IEC_ERR_STATE。改了配置版本加一。 */
        svSet92le = down(linker, "iec_sv_set_92le", MethodType.methodType(int.class, MemoryAddress.class, int.class, int.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT, CLinker.C_INT));
        /* amp/q 各 nch 个通道；dst/cap 装采样 ASDU；out_len 写长度。 */
        sv92lePack = down(linker, "iec_sv_92le_pack", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, int.class, MemoryAddress.class, long.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_INT, CLinker.C_POINTER, CLinker.C_LONG_LONG, CLinker.C_POINTER));
        /* sample/n 是采样块；ch 从 0 起；amp/q 输出该通道。 */
        sv92leGet = down(linker, "iec_sv_92le_get", MethodType.methodType(int.class, MemoryAddress.class, long.class, int.class, MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_LONG_LONG, CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER));
        /* 发布该 SvCB 当前采样队列为一帧以太网。 */
        svPublish = down(linker, "iec_sv_publish", MethodType.methodType(int.class, MemoryAddress.class, int.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT));
        /* 设置采样值 62351-6 密钥。参数与 iec_goose_set_sec 相同。 */
        svSetSec = down(linker, "iec_sv_set_sec", MethodType.methodType(int.class, MemoryAddress.class, int.class, MemoryAddress.class, long.class, int.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT, CLinker.C_POINTER, CLinker.C_LONG_LONG, CLinker.C_INT));
        /* 登记采样值 62351-6 下一把密钥。参数与 iec_sv_set_sec 相同。alg 为 0 清除下一把。 */
        svSetSecNext = down(linker, "iec_sv_set_sec_next", MethodType.methodType(int.class, MemoryAddress.class, int.class, MemoryAddress.class, long.class, int.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT, CLinker.C_POINTER, CLinker.C_LONG_LONG, CLinker.C_INT));
        /* 装置侧打开或关闭采样值发布（与主站写该控制块使能同一套状态）。 */
        svEnable = down(linker, "iec_sv_enable", MethodType.methodType(int.class, MemoryAddress.class, int.class, int.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT, CLinker.C_INT));
        /* 读 SvCB.DstAddress（PHYCOMADDR）。mac 必填；prio/vlan/appid 可空。 */
        svPhyaddr = down(linker, "iec_sv_phyaddr", MethodType.methodType(int.class, MemoryAddress.class, int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER));
        /* 写 SvCB.DstAddress。MSVCB 目的必须是组播，USVCB 必须是单播；PRIORITY 0–7，VLAN-ID 0–4095；APPID 只能 4000–7FFF；正在发布时返回 IEC_ERR_STATE。APPID 和目的 MAC 都不能和其他 GOOSE/SV 控制块重复。 */
        svSetPhyaddr = down(linker, "iec_sv_set_phyaddr", MethodType.methodType(int.class, MemoryAddress.class, int.class, MemoryAddress.class, byte.class, short.class, short.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT, CLinker.C_POINTER, CLinker.C_CHAR, CLinker.C_SHORT, CLinker.C_SHORT));
        /* 解开采样值以太网帧：采样标识、采样计数、采样内容。 */
        svDecode = down(linker, "iec_sv_decode", MethodType.methodType(int.class, MemoryAddress.class, long.class, MemoryAddress.class, long.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_LONG_LONG, CLinker.C_POINTER, CLinker.C_LONG_LONG, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER));
        /* 解开 savPdu 里全部 ASDU（含可选 datSet/refrTm/smpRate/smpMod/gmIdentity）。max 为 asdu 数组容量。 */
        svDecodeN = down(linker, "iec_sv_decode_n", MethodType.methodType(int.class, MemoryAddress.class, long.class, MemoryAddress.class, int.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_LONG_LONG, CLinker.C_POINTER, CLinker.C_INT, CLinker.C_POINTER));
        /* 一帧发布的 ASDU 个数 noASDU，夹在 1～255。正在发布时返回 IEC_ERR_STATE。组态改了 ConfRev 加一。 SMVSettings nofASDU 为 Fix 时同样失败。 */
        svSetNoasdu = down(linker, "iec_sv_set_noasdu", MethodType.methodType(int.class, MemoryAddress.class, int.class, int.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT, CLinker.C_INT));
        /* 9-2 ASDU 可选字段位，见 IEC_SVOPT_*。0 表示用缺省（全开常用项）。保留位失败。正在发布时返回 IEC_ERR_STATE。 SMVSettings optFields 为 Fix 时同样失败。 */
        svSetOpt = down(linker, "iec_sv_set_opt", MethodType.methodType(int.class, MemoryAddress.class, int.class, int.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT, CLinker.C_INT));
        /* Ed2.1 起：写入 ASDU 的 gmIdentity（8 字节 PTP 时钟标识）。gm_id 为空则去掉该字段。 第 1、2 版没有这项，返回 IEC_ERR_STATE。正在发布时返回 IEC_ERR_STATE。写入后发布时 OptFlds 会带 IEC_SVOPT_GMID。 */
        svSetGmid = down(linker, "iec_sv_set_gmid", MethodType.methodType(int.class, MemoryAddress.class, int.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT, CLinker.C_POINTER));
        /* 读出当前 SvCB 的 gmIdentity。尚未写入则 IEC_ERR_STATE。 */
        svGmid = down(linker, "iec_sv_gmid", MethodType.methodType(int.class, MemoryAddress.class, int.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT, CLinker.C_POINTER));
        /* 把当前数据集打进采样队列。noASDU>1 时先多次 capture 再 publish，各 ASDU seqData 不同。 */
        svCapture = down(linker, "iec_sv_capture", MethodType.methodType(int.class, MemoryAddress.class, int.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT));
        /* 外层 VLAN（QinQ）。outer 为 0 表示只打一层。outer 超过 4095 失败。正在发布时返回 IEC_ERR_STATE。改了配置版本加一。 */
        svSetQinq = down(linker, "iec_sv_set_qinq", MethodType.methodType(int.class, MemoryAddress.class, int.class, short.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT, CLinker.C_SHORT));
        /* 开关该 GOOSE 控制块的 QinQ 双层 VLAN。 */
        gooseSetQinq = down(linker, "iec_goose_set_qinq", MethodType.methodType(int.class, MemoryAddress.class, int.class, short.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT, CLinker.C_SHORT));
        /* 读 QinQ 外层 VLAN-ID。没装或只打一层时 *outer 为 0。 */
        svQinq = down(linker, "iec_sv_qinq", MethodType.methodType(int.class, MemoryAddress.class, int.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT, CLinker.C_POINTER));
        /* 读 GOOSE QinQ 外层 VLAN-ID。只打一层时为 0。 */
        gooseQinq = down(linker, "iec_goose_qinq", MethodType.methodType(int.class, MemoryAddress.class, int.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT, CLinker.C_POINTER));
        /* GOOSE INTEGER 定长。enable>0 强制 4 字节；0 压缩；<0 跟随版本（Ed2.1 起定长）。正在发布时返回 IEC_ERR_STATE。 */
        gooseSetFixed = down(linker, "iec_goose_set_fixed", MethodType.methodType(int.class, MemoryAddress.class, int.class, int.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT, CLinker.C_INT));
        /* 当前是否按定长编码。 */
        gooseFixed = down(linker, "iec_goose_fixed", MethodType.methodType(int.class, MemoryAddress.class, int.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT));
        /* SV INTEGER 定长。enable 含义同 iec_goose_set_fixed。Ed2.1 起按 9-2 宽度。正在发布时返回 IEC_ERR_STATE。 */
        svSetFixed = down(linker, "iec_sv_set_fixed", MethodType.methodType(int.class, MemoryAddress.class, int.class, int.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT, CLinker.C_INT));
        /* 该采样值控制块是否按 Ed2.1 定长编码。 */
        svFixed = down(linker, "iec_sv_fixed", MethodType.methodType(int.class, MemoryAddress.class, int.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT));
        /* 按 svID/APPID/confRev 写入匹配的 SvCB 数据集；仿真帧在未进仿真时丢掉。 ExtRef 仅 serviceType=SMV 或 srcCBName 对上 SvCB，避免把 GOOSE 虚端子写成 seqData。 seqData 里 Unicode 必须是合法 UTF-8；VisibleString 只能是 ISO 646 可打印字符 */
        svApply = down(linker, "iec_sv_apply", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, long.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_LONG_LONG));
        /* 订阅侧：该 SvCB 最近一帧未超时（缺省 1 秒）。index 从 0 起，越界返回 0。 */
        svLive = down(linker, "iec_sv_live", MethodType.methodType(int.class, MemoryAddress.class, int.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT));
        /* 装置侧日志条目的 Journal 变量。dst 依次排出各条里的 MMS Data；out_len 可空。没有变量时长度为 0。 每条 Journal-Variable 名字后面只能有一条 Data。名字写成 domain/LN$FC$数据名。 */
        logVars = down(linker, "iec_log_vars", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, long.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_LONG_LONG, CLinker.C_POINTER));
        /* name 不能空，且只能是 ISO 646 可打印字符。同名覆盖。最多 256 份，单份最多 64MiB。 SCL Services 没开 FileHandling 时返回 IEC_ERR_STATE。 */
        fileAdd = down(linker, "iec_file_add", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, long.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_LONG_LONG));
        /* 按文件名取出进程内文件内容和长度。 */
        fileGet = down(linker, "iec_file_get", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER));
        /* 删除进程内文件。 */
        fileDelete = down(linker, "iec_file_delete", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER));
        /* from 旧名，to 新名。文件名不能空，且只能是 ISO 646 可打印字符。 */
        fileRename = down(linker, "iec_file_rename", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER));
        /* 推进控制超时、报告周期和 GOOSE 重传。now_ms 是单调毫秒。采样值要显式 publish。 */
        runtimeTick = down(linker, "iec_runtime_tick", MethodType.methodType(void.class, MemoryAddress.class, int.class), FunctionDescriptor.ofVoid(CLinker.C_POINTER, CLinker.C_INT));
        /* 已接受的 MMS 连接数（含尚未关联）。 */
        serverConnCount = down(linker, "iec_server_conn_count", MethodType.methodType(int.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER));
        /* 同时接受的 MMS 连接上限。n 夹在 1～IEC_MMS_ASSOC_MAX。已占用槽位不受影响。 */
        serverSetMaxConn = down(linker, "iec_server_set_max_conn", MethodType.methodType(int.class, MemoryAddress.class, int.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT));
        /* 关联建立/拆除通知。fn 为 NULL 取消。 */
        serverSetAssocHook = down(linker, "iec_server_set_assoc_hook", MethodType.methodType(void.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.ofVoid(CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER));
        /* TCP 保活。idle_s 为 0 关闭。缺省 IEC_KA_IDLE/INTVL/CNT，装置与主站同一套。 */
        serverSetKeepalive = down(linker, "iec_server_set_keepalive", MethodType.methodType(int.class, MemoryAddress.class, int.class, int.class, int.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT, CLinker.C_INT, CLinker.C_INT));
        /* 设置客户端 TCP 保活，与服务端同一套参数。 */
        clientSetKeepalive = down(linker, "iec_client_set_keepalive", MethodType.methodType(int.class, MemoryAddress.class, int.class, int.class, int.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT, CLinker.C_INT, CLinker.C_INT));
        /* 服务端在报文传输前先做加密握手。 */
        serverSetTls = down(linker, "iec_server_set_tls", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER));
        /* 双向 TLS：握手时要客户端证书。ca_file 可空。须先 set_tls。 SCL 关掉 none 且只开证书或强认证时，即使没调本函数也会要客户端证书。 */
        serverSetTlsCa = down(linker, "iec_server_set_tls_ca", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER));
        /* 设置服务端 ACSE 口令；空串表示不要求认证。 */
        serverSetPassword = down(linker, "iec_server_set_password", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER));
        /* IEC 62351-4：服务端 ACSE 证书。cert/key 为 PEM；路径不存在时实验室自签。 打开后 AARQ 必须带对端证书，AARE 回本端证书。ca_file 可空。 */
        serverSetAcseCert = down(linker, "iec_server_set_acse_cert", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER));
        /* 把认证口令写入关联请求。 */
        clientSetPassword = down(linker, "iec_client_set_password", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER));
        /* 8-1 OSI 选择子。tsel/ssel/psel 为十六进制如 0001；ap_title 如 1,3,9999,23；ae_qual 小于 0 表示不发。 */
        clientSetOsi = down(linker, "iec_client_set_osi", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, int.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_INT));
        /* 服务端 COTP CC / AARE 用的选择子，写在模型 osi 上。SCL 已填则不必再调。 关联时被叫 PSEL 必须与模型选择子一致。模型配置了 AP-title 或 AE-qualifier 时，AARQ 必须对上。 */
        serverSetOsi = down(linker, "iec_server_set_osi", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, int.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_INT));
        /* 非 0 表示本构建能做 TLS 客户端握手。 */
        tlsSupported = down(linker, "iec_tls_supported", MethodType.methodType(int.class), FunctionDescriptor.of(CLinker.C_INT));
        /* 对端装置的 61850 版本档。缺省最新档 Ed2.2（IEC_EDITION_LATEST）。 整套 8-1/9-2 不向下兼容，Ed1 装置须 set_ed。 */
        clientSetEdition = down(linker, "iec_client_set_edition", MethodType.methodType(int.class, MemoryAddress.class, int.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT));
        /* 主站按短名指定对端档；连 Ed1 装置必须调这个。 */
        clientSetEditionName = down(linker, "iec_client_set_edition_name", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER));
        /* 读当前客户端会话的通讯档数值。 */
        clientEdition = down(linker, "iec_client_edition", MethodType.methodType(int.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER));
        /* 读当前客户端会话的通讯档短名。 */
        clientEditionName = down(linker, "iec_client_edition_name", MethodType.methodType(MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_POINTER, CLinker.C_POINTER));
        /* 对端版本档是否具备 feat。compat 视为全开。 */
        clientEditionHas = down(linker, "iec_client_edition_has", MethodType.methodType(int.class, MemoryAddress.class, int.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT));
        /* 先 TLS 再 COTP/MMS。ca_file 为 PEM 信任锚，空则走系统信任库。端口常见 3782。 */
        clientConnectTls = down(linker, "iec_client_connect_tls", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, short.class, int.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_SHORT, CLinker.C_INT, CLinker.C_POINTER));
        /* 客户端证书。随后 connect_tls 送给对端。Windows 上路径不存在时自签。路径超长返回 IEC_ERR_ARG。 */
        clientSetTls = down(linker, "iec_client_set_tls", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER));
        /* IEC 62351-4：客户端 ACSE 证书。随后关联请求带证书，并校验 AARE 里的服务端证书。 */
        clientSetAcseCert = down(linker, "iec_client_set_acse_cert", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER));
        /* 关联协商结果。max_pdu 是 MMS PDU 上限；outstanding 是未完成确认请求上限。 */
        clientMaxPdu = down(linker, "iec_client_max_pdu", MethodType.methodType(int.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER));
        /* 关联协商的未完成确认请求上限。 */
        clientOutstanding = down(linker, "iec_client_outstanding", MethodType.methodType(int.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER));
        /* 最近一次已发出确认请求的 invokeID。尚未发过确认请求时为 0。确认响应必须带回同一 invokeID。 */
        clientLastInvoke = down(linker, "iec_client_last_invoke", MethodType.methodType(int.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER));
        /* 发出读请求但不收响应，占用一条 outstanding。 */
        clientPostRead = down(linker, "iec_client_post_read", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER));
        /* 发出写请求但不收响应，占用一条 outstanding。val 必须刚好是一条 MMS Data。 */
        clientPostWrite = down(linker, "iec_client_post_write", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, long.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_LONG_LONG));
        /* 收取一条 MMS PDU（配合 post_read / post_write）。应答必须是 Read 或 Write，invokeID 对上尚未完成的请求。 */
        clientWaitMms = down(linker, "iec_client_wait_mms", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, long.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_LONG_LONG, CLinker.C_POINTER));
        clientSetNonblock = down(linker, "iec_client_set_nonblock", MethodType.methodType(int.class, MemoryAddress.class, int.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT));
        clientNonblock = down(linker, "iec_client_nonblock", MethodType.methodType(int.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER));
        clientPoll = down(linker, "iec_client_poll", MethodType.methodType(int.class, MemoryAddress.class, int.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT));
        /* 取消指定 invoke 的未完成确认请求。已完成或不存在则失败。Cancel-Response / Cancel-Error 必须带回同一 invoke。 */
        clientCancelInvoke = down(linker, "iec_client_cancel_invoke", MethodType.methodType(int.class, MemoryAddress.class, int.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT));
        /* 一次读多个 MMS 变量，各成员 Data 依次排在 dst；任一条失败则整次失败。 */
        clientReadN = down(linker, "iec_client_read_n", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, int.class, MemoryAddress.class, long.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_INT, CLinker.C_POINTER, CLinker.C_LONG_LONG, CLinker.C_POINTER));
        /* 一次写多个 MMS 变量。 */
        clientWriteN = down(linker, "iec_client_write_n", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, int.class, MemoryAddress.class, long.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_INT, CLinker.C_POINTER, CLinker.C_LONG_LONG));
        /* 8-1 AlternateAccess：读数组元素或结构成员。index<0 不选下标；comp 空不选成员。dst 是一条 MMS Data。 */
        clientReadAlt = down(linker, "iec_client_read_alt", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, int.class, MemoryAddress.class, MemoryAddress.class, long.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_LONG_LONG, CLinker.C_POINTER));
        /* 8-1 AlternateAccess：写数组元素或结构成员。val 必须刚好是一条 MMS Data。 */
        clientWriteAlt = down(linker, "iec_client_write_alt", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, int.class, MemoryAddress.class, MemoryAddress.class, long.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_LONG_LONG));
        /* 读一条服务端主动送来的信息报告。 */
        clientReadReport = down(linker, "iec_client_read_report", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, long.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_LONG_LONG, CLinker.C_POINTER));
        /* 读一条已收到的报告，并按可选字段拆开。out/data 均可空。 */
        clientParseReport = down(linker, "iec_client_parse_report", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, long.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_LONG_LONG, CLinker.C_POINTER));
        /* 读 MMS 无符号整数叶子。 */
        clientReadUint = down(linker, "iec_client_read_uint", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER));
        /* 写 MMS 无符号整数叶子。 */
        clientWriteUint = down(linker, "iec_client_write_uint", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, int.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_INT));
        /* INT64U 叶子。读时 32 位无符号会提升成 uint64；写超出 uint32 的值到 INT32U 叶子会被拒绝。 */
        clientReadUint64 = down(linker, "iec_client_read_uint64", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER));
        /* 写 INT64U；超出 uint32 的值写到 INT32U 叶子会被拒绝。 */
        clientWriteUint64 = down(linker, "iec_client_write_uint64", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, long.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_LONG_LONG));
        /* INT128U。be 为 16 字节无符号大端。较短 Unsigned 会零扩展；超过目标叶子宽度会被拒绝。 */
        clientReadUint128 = down(linker, "iec_client_read_uint128", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER));
        /* 写 INT128U；超过目标叶子宽度会被拒绝。 */
        clientWriteUint128 = down(linker, "iec_client_write_uint128", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER));
        /* 读 MMS 有符号整数叶子。 */
        clientReadInt = down(linker, "iec_client_read_int", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER));
        /* 写 MMS 有符号整数叶子。 */
        clientWriteInt = down(linker, "iec_client_write_int", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, int.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_INT));
        /* INT64 叶子。读时 32 位整数会提升成 int64；写超出 int32 的值到 INT32 叶子会被拒绝。 */
        clientReadInt64 = down(linker, "iec_client_read_int64", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER));
        /* 写 INT64；超出 int32 的值写到 INT32 叶子会被拒绝。 */
        clientWriteInt64 = down(linker, "iec_client_write_int64", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, long.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_LONG_LONG));
        /* INT128。be 为 16 字节大端二进制补码。较短 INTEGER 会符号扩展；超过 8 字节的值写到较窄叶子会被拒绝。 */
        clientReadInt128 = down(linker, "iec_client_read_int128", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER));
        /* 写 INT128；超过目标叶子宽度会被拒绝。 */
        clientWriteInt128 = down(linker, "iec_client_write_int128", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER));
        /* 写控制结构。顺序是 ctlVal、origin、ctlNum、T、Test、Check。 ctl_val 是布尔控制值；ctl_num 是序号 0～255；test 非 0 为测试；check 只能是 bit0 同期和 bit1 联锁。 */
        clientWriteControl = down(linker, "iec_client_write_control", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, int.class, int.class, int.class, int.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_INT, CLinker.C_INT, CLinker.C_INT, CLinker.C_INT));
        /* Select：读 SBO。item 可以是 …$SBO、…$SBOw、…$Oper、…$Cancel 或数据对象名（自动加 $SBO）。 普通选择成功时 dst 写出对象引用 domain/LN$CO$DO；非 SBO 或已被他人选中时失败（空引用）。 */
        clientSelect = down(linker, "iec_client_select", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, long.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_LONG_LONG));
        /* SelectWithValue：写 SBOw。item 可以是 …$SBOw、…$Oper、…$Cancel 或数据对象名（自动加 $SBOw）。 */
        clientSelectWithValue = down(linker, "iec_client_select_with_value", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, int.class, int.class, int.class, int.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_INT, CLinker.C_INT, CLinker.C_INT, CLinker.C_INT));
        /* Operate：写 Oper。item 规则同 select_with_value，换成 $Oper。 */
        clientOperate = down(linker, "iec_client_operate", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, int.class, int.class, int.class, int.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_INT, CLinker.C_INT, CLinker.C_INT, CLinker.C_INT));
        /* Cancel：写 Cancel，解除选择。item 规则同 select_with_value，换成 $Cancel。 */
        clientControlCancel = down(linker, "iec_client_control_cancel", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, int.class, int.class, int.class, int.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_INT, CLinker.C_INT, CLinker.C_INT, CLinker.C_INT));
        /* 按 IecCtlCmd 写 Oper/SBOw/Cancel：ctlVal 可以是布尔、双点、整数、浮点；带 origin。 orCat 只能 0～8；orIdent 最长 64；Check 只能两位；双点 ctlVal 只能 0～3。 */
        clientWriteControlCmd = down(linker, "iec_client_write_control_cmd", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER));
        /* TimeActivatedOperate。oper_tm 为 8 字节 UTC，到点才改状态。其它入参同 write_control。 */
        clientWriteControlTm = down(linker, "iec_client_write_control_tm", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, int.class, int.class, int.class, int.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_INT, CLinker.C_INT, CLinker.C_INT, CLinker.C_INT, CLinker.C_POINTER));
        /* TimeActivatedOperate：把 item 改成 Oper 再写带 operTm 的控制结构。到点才改过程状态。 */
        clientTimeOperate = down(linker, "iec_client_time_operate", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, int.class, int.class, int.class, int.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_INT, CLinker.C_INT, CLinker.C_INT, CLinker.C_INT, CLinker.C_POINTER));
        /* 最近一次写请求前面捎带的信息报告：失败是 LastApplError，增强安全成功是 CommandTermination。 dst/cap 是缓冲区；out_len 写长度，可空。 */
        clientControlNote = down(linker, "iec_client_control_note", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, long.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_LONG_LONG, CLinker.C_POINTER));
        /* 解开控制信息报告：失败原因或成功结束通知。 */
        parseControlNote = down(linker, "iec_parse_control_note", MethodType.methodType(int.class, MemoryAddress.class, long.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_LONG_LONG, CLinker.C_POINTER));
        /* 解开本客户端最近一次捎带的控制信息报告。无报告时 IEC_ERR_STATE。 */
        clientParseControlNote = down(linker, "iec_client_parse_control_note", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER));
        /* 位串。bit0 是报文里的第一位。OptFlds 为 10 位，TrgOps 为 6 位。 */
        clientReadBitstr = down(linker, "iec_client_read_bitstr", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER));
        /* bits 不能超出 bit_len 位。 */
        clientWriteBitstr = down(linker, "iec_client_write_bitstr", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, int.class, int.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_INT, CLinker.C_INT));
        /* 任意长度 MMS 位串。bytes/dst 的 bit0 在第一字节最高位。 */
        clientReadBitstrBytes = down(linker, "iec_client_read_bitstr_bytes", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, long.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_LONG_LONG, CLinker.C_POINTER));
        /* 最后一字节未用位必须为 0。 */
        clientWriteBitstrBytes = down(linker, "iec_client_write_bitstr_bytes", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, int.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_INT));
        /* dst/cap 装可见字符串。目标缓冲装不下时失败，不截断。内容须为 ISO 646 可打印字符。 */
        clientReadVis = down(linker, "iec_client_read_vis", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, long.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_LONG_LONG));
        /* text 须为 ISO 646 可打印字符。 */
        clientWriteVis = down(linker, "iec_client_write_vis", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER));
        /* 记下可见字符串上限。未 data_def 时写前按这个上限预检。cap 为 0 清掉，写回按 255。 */
        clientSetVisCap = down(linker, "iec_client_set_vis_cap", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, int.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_INT));
        /* 已记下的可见字符串上限。没有则返回 0。 */
        clientVisCap = down(linker, "iec_client_vis_cap", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER));
        /* Unicode255 叶子。读时 VisibleString 会按 UTF-8 文本收下；写时按 MMSString（0x90）编码。 目标缓冲装不下时失败，不截断。内容须为合法 UTF-8 且不能夹 0。 */
        clientReadUtf8 = down(linker, "iec_client_read_utf8", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, long.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_LONG_LONG));
        /* 写 Unicode255，按 MMSString（0x90）编码。 */
        clientWriteUtf8 = down(linker, "iec_client_write_utf8", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER));
        /* 写八位组，用于报告控制块的 EntryID。data/len 是内容。 */
        clientWriteOctets = down(linker, "iec_client_write_octets", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, long.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_LONG_LONG));
        /* 读八位组。dst/cap 装内容；out_len 写长度，可空。 */
        clientReadOctets = down(linker, "iec_client_read_octets", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, long.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_LONG_LONG, CLinker.C_POINTER));
        /* 读 8 字节 UTC。utc 写出时间戳。 */
        clientReadUtc = down(linker, "iec_client_read_utc", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER));
        /* 写 8 字节 UTC。utc 是要写入的时间戳。 */
        clientWriteUtc = down(linker, "iec_client_write_utc", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER));
        /* 名字列表。buf 里每行一个 LN$FC$DO。name_class 见 IEC_NAME_*。目标缓冲装不下时失败，不截断。 domain 若给出则不能空，且只能是 ISO 646 可打印字符。列逻辑设备时 domain 可空。 */
        clientNameCount = down(linker, "iec_client_name_count", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER));
        /* 列出命名变量。GetNameList 的 moreFollows 若出现必须是 1 字节 BOOLEAN；没带时按 ISO 缺省 TRUE。名字不能空。 名单后面不能剩半截。moreFollows 只能出现一次。应答服务体只能带名单和 moreFollows。名单里只能是名字，且不能空。 */
        clientNames = down(linker, "iec_client_names", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, long.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_LONG_LONG));
        /* 按对象类列出名字。 */
        clientNamesOf = down(linker, "iec_client_names_of", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, int.class, MemoryAddress.class, long.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_INT, CLinker.C_POINTER, CLinker.C_LONG_LONG));
        /* GetServerDirectory。kind 见 IEC_DIR_*。 */
        clientDirectory = down(linker, "iec_client_directory", MethodType.methodType(int.class, MemoryAddress.class, int.class, MemoryAddress.class, long.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT, CLinker.C_POINTER, CLinker.C_LONG_LONG));
        /* 取服务器里的逻辑设备目录（GetServerDirectory，LOGICAL-DEVICE）。 */
        clientServerDir = down(linker, "iec_client_server_dir", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, long.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_LONG_LONG));
        /* MMS Identify。vendor/model/revision 都是可见字符串，vcap/mcap/rcap 是各自缓冲区长度。目标缓冲装不下时失败，不截断。 三段内容须为 ISO 646 可打印字符，且都不能空。厂家、型号、版本和可选语法表各只能出现一次。其余标签失败。 */
        clientIdentify = down(linker, "iec_client_identify", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, long.class, MemoryAddress.class, long.class, MemoryAddress.class, long.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_LONG_LONG, CLinker.C_POINTER, CLinker.C_LONG_LONG, CLinker.C_POINTER, CLinker.C_LONG_LONG));
        /* 读服务器状态：逻辑状态 0 允许改，物理状态 0 表示运行。 */
        clientStatus = down(linker, "iec_client_status", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER));
        /* GetDataDefinition。kind 里写 bool/int/uint/float/bitstr/vis/utc/octet/struct。类型描述后面不能剩半截。整数/位串/字符串/八位组/浮点必须带宽度。结构分量必须带名字和类型；数组必须带个数和元素类型。应答必须带且只能带一次 1 字节 mmsDeletable 和一份类型描述。 */
        clientDataDef = down(linker, "iec_client_data_def", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, long.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_LONG_LONG));
        /* GetDataDefinition 嵌套文本，如 struct{stVal:bool,q:bitstr} 或 array[4]:float。类型描述后面不能剩半截。 结构分量必须带名字和类型；数组必须带个数和元素类型。 */
        clientDataDefText = down(linker, "iec_client_data_def_text", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, long.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_LONG_LONG));
        /* 数据集。名字是 LN$数据集。读回各成员的 MMS Data 依次排在缓冲区里。 */
        clientDatasetNames = down(linker, "iec_client_dataset_names", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, long.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_LONG_LONG));
        /* 先拉目录，访问结果条数必须等于成员数。成功结果必须是 MMS Data 标签。 */
        clientReadDataset = down(linker, "iec_client_read_dataset", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, long.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_LONG_LONG, CLinker.C_POINTER));
        /* GetDataSetDirectory。应答里域名和成员名必须成对，且必须带且只能带一次 1 字节 mmsDeletable。名单后面不能剩半截。 应答服务体只能带 mmsDeletable 和成员表。成员表里只能是 SEQUENCE，且每条必须带 ObjectName。 */
        clientDatasetDir = down(linker, "iec_client_dataset_dir", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, long.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_LONG_LONG));
        /* members 是 nmem 个 MMS 成员名。至少要有一个成员。domain/item/成员名只能是 ISO 646 可打印字符。 应答必须是 DefineNamedVariableList 空响应。 */
        clientCreateDataset = down(linker, "iec_client_create_dataset", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, int.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_INT));
        /* SetDataSetValues。values/len 是各成员 MMS Data 依次拼接。写入 Data 必须刚好是若干条 TLV，且每条必须是 MMS Data 标签。 写结果条数必须等于写入的 Data 条数。 */
        clientWriteDataset = down(linker, "iec_client_write_dataset", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, long.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_LONG_LONG));
        /* 应答必须带且只能各带一次 numberMatched 和 numberDeleted；两者都非 0 才算删掉。 应答服务体只能带这两个计数。 */
        clientDeleteDataset = down(linker, "iec_client_delete_dataset", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER));
        /* 打开远端文件，写出句柄和长度。 */
        clientFileOpen = down(linker, "iec_client_file_open", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER));
        /* 按句柄读一块远端文件内容。 */
        clientFileRead = down(linker, "iec_client_file_read", MethodType.methodType(int.class, MemoryAddress.class, int.class, MemoryAddress.class, long.class, MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT, CLinker.C_POINTER, CLinker.C_LONG_LONG, CLinker.C_POINTER, CLinker.C_POINTER));
        /* FileClose 必须带 frsmID。应答应为空。 */
        clientFileClose = down(linker, "iec_client_file_close", MethodType.methodType(int.class, MemoryAddress.class, int.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT));
        /* FileDelete 应答应为空。 */
        clientFileDelete = down(linker, "iec_client_file_delete", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER));
        /* FileRename 应答应为空。 */
        clientFileRename = down(linker, "iec_client_file_rename", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER));
        /* 文件目录应答服务体只能带条目表和 moreFollows。条目必须是 SEQUENCE，且必须带 FileName 和 FileAttributes。 FileName 不能空；FileAttributes 必须带 sizeOfFile。 */
        clientFileDir = down(linker, "iec_client_file_dir", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, long.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_LONG_LONG));
        /* 读远端文件长度和最近修改时间。 */
        clientFileAttr = down(linker, "iec_client_file_attr", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER));
        /* 把源文件拉到服务端目标名（对端来取或进程内复制）。 */
        clientFileObtain = down(linker, "iec_client_file_obtain", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER));
        /* 在客户端侧准备文件，供对端来拉。 */
        clientFileAdd = down(linker, "iec_client_file_add", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, long.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_LONG_LONG));
        /* 客户端作为文件服务时的 FileRead 块长。n 为 0 恢复 4096。 */
        clientSetFileChunk = down(linker, "iec_client_set_file_chunk", MethodType.methodType(int.class, MemoryAddress.class, long.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_LONG_LONG));
        /* 读客户端作为文件服务时的 FileRead 块长。 */
        clientFileChunk = down(linker, "iec_client_file_chunk", MethodType.methodType(long.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_LONG_LONG, CLinker.C_POINTER));
        /* GetFile：连续 FileOpen/FileRead/FileClose，把内容写入 dst。out_len 写长度，可空。 */
        clientFileGet = down(linker, "iec_client_file_get", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, long.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_LONG_LONG, CLinker.C_POINTER));
        /* 读出缓冲或非缓冲报告控制块当前各属性。item 是 LN$BR$实例 或 LN$RP$实例。 */
        clientGetRcb = down(linker, "iec_client_get_rcb", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER));
        /* 读出 GOOSE 控制块当前各属性。item 是 LN$GO$控制块。 */
        clientGetGocb = down(linker, "iec_client_get_gocb", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER));
        /* 读出组播或单播采样值控制块当前各属性。item 是 LN$MS$ 或 LN$US$ 控制块。 */
        clientGetSvcb = down(linker, "iec_client_get_svcb", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER));
        /* 读出定值组控制块当前各属性。item 如 LLN0$SP$SGCB。 */
        clientGetSgcb = down(linker, "iec_client_get_sgcb", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER));
        /* 切换当前生效的定值组 / 选定要编辑的定值组 / 确认编辑组。sg 从 1 起。item 是 LN$SP$SGCB。SGCB 已被别的客户端预留时失败。 */
        clientSgSelectActive = down(linker, "iec_client_sg_select_active", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, int.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_INT));
        /* 选定要编辑的定值组，组号从 1 起。 */
        clientSgSelectEdit = down(linker, "iec_client_sg_select_edit", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, int.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_INT));
        /* 确认编辑组，新定值要等切换到激活组后才读到。 */
        clientSgConfirm = down(linker, "iec_client_sg_confirm", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER));
        /* 读出日志控制块当前各属性。item 是 LN$LG$控制块。 */
        clientGetLcb = down(linker, "iec_client_get_lcb", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER));
        /* 打开或关闭控制块：报告上送、GOOSE 发布、采样值发布、记日志。定值组没有这项。 */
        clientCbEnable = down(linker, "iec_client_cb_enable", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, int.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_INT));
        /* 读控制块当前是否已打开。enabled 写出 0 关、1 开。 */
        clientCbEnabled = down(linker, "iec_client_cb_enabled", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER));
        /* 对该报告发总召唤，立刻上送当前数据集。item 是 LN$BR$或 LN$RP$实例。 */
        clientReportGi = down(linker, "iec_client_report_gi", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER));
        /* 清空缓冲报告里已缓存的条目。非缓冲报告没有这项。item 是 LN$BR$实例。RptEna 为真时失败。 */
        clientReportPurge = down(linker, "iec_client_report_purge", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER));
        /* 按条目标识对齐缓冲：丢掉编号不大于 id 的已缓存报告。非缓冲报告没有这项。id 为 8 字节。RptEna 为真时失败。 */
        clientReportSync = down(linker, "iec_client_report_sync", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER));
        /* 设置报告可选字段（是否带序号、时标、数据集名等，10 位，见 IEC_RPT_*）。报告已打开时不能改。 服务端只接受 9 或 10 位；bit0 不能置。 */
        clientReportOptflds = down(linker, "iec_client_report_optflds", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, int.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_INT));
        /* 设置报告触发条件（数据变化、品质变化、总召唤等，6 位）。报告已打开时不能改。 */
        clientReportTrgops = down(linker, "iec_client_report_trgops", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, int.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_INT));
        /* 设置报告缓冲等待时间（毫秒，到期再发）。报告已打开时不能改。 */
        clientReportBuftm = down(linker, "iec_client_report_buftm", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, int.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_INT));
        /* 设置报告完整性周期（毫秒，到期发全数据；0 表示不按周期发）。报告已打开时不能改。 */
        clientReportIntgpd = down(linker, "iec_client_report_intgpd", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, int.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_INT));
        /* 设置报告标识字符串。报告已打开时不能改。rptid 只能是 ISO 646 可打印字符。 */
        clientReportRptid = down(linker, "iec_client_report_rptid", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER));
        /* 设置报告关联的数据集。找不到数据集则失败。报告已打开时不能改。 */
        clientReportDatset = down(linker, "iec_client_report_datset", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER));
        /* 设置 GOOSE 事件后最短重传间隔（毫秒）。正在发布时不能改。 */
        clientGocbMintime = down(linker, "iec_client_gocb_mintime", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, int.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_INT));
        /* 设置 GOOSE 稳定后心跳重传间隔（毫秒）。正在发布时不能改。 */
        clientGocbMaxtime = down(linker, "iec_client_gocb_maxtime", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, int.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_INT));
        /* 设置 GOOSE 应用标识。正在发布时不能改。组态改了配置版本加一。 */
        clientGocbGoid = down(linker, "iec_client_gocb_goid", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER));
        /* 设置 GOOSE 关联的数据集。找不到数据集则失败。正在发布时不能改。 */
        clientGocbDatset = down(linker, "iec_client_gocb_datset", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER));
        /* 设置 GOOSE 报文里整数是否定长编码。第 2.1 版起才有；正在发布时不能改。组态改了配置版本加一。 */
        clientGocbFixed = down(linker, "iec_client_gocb_fixed", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, int.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_INT));
        /* 设置采样率。超过 65535 失败。正在发布时不能改。组态改了配置版本加一。 */
        clientSvcbSmprate = down(linker, "iec_client_svcb_smprate", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, int.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_INT));
        /* 设置组播/单播采样标识。正在发布时不能改。组态改了配置版本加一。 */
        clientSvcbSvid = down(linker, "iec_client_svcb_svid", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER));
        /* 设置采样模式：只能 0/1/2。第 1 版没有这项。正在发布时不能改。 */
        clientSvcbSmpmod = down(linker, "iec_client_svcb_smpmod", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, int.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_INT));
        /* 设置采样同步标识：0 未同步，1 本地，2 全局。正在发布时不能改。组态改了配置版本加一。 */
        clientSvcbSmpsynch = down(linker, "iec_client_svcb_smpsynch", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, int.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_INT));
        /* 设置一帧以太网里装几个采样块（1～255）。正在发布时不能改。 */
        clientSvcbNoasdu = down(linker, "iec_client_svcb_noasdu", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, int.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_INT));
        /* 设置采样值可选字段（时标、采样率等，8 位，见 IEC_SVOPT_*）。正在发布时不能改。 */
        clientSvcbOptflds = down(linker, "iec_client_svcb_optflds", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, int.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_INT));
        /* 设置采样值报文里整数是否定长编码。第 2.1 版起才有；正在发布时不能改。组态改了配置版本加一。 */
        clientSvcbFixed = down(linker, "iec_client_svcb_fixed", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, int.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_INT));
        /* 设置采样值关联的数据集。找不到数据集则失败。正在发布时不能改。 */
        clientSvcbDatset = down(linker, "iec_client_svcb_datset", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER));
        /* 设置日志触发条件（数据变化等，6 位）。正在记日志时不能改。 */
        clientLcbTrgops = down(linker, "iec_client_lcb_trgops", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, int.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_INT));
        /* 设置日志完整性周期（毫秒；0 表示不按周期记）。正在记日志时不能改。 */
        clientLcbIntgpd = down(linker, "iec_client_lcb_intgpd", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, int.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_INT));
        /* 设置日志缓冲等待时间（毫秒）。正在记日志时不能改。 */
        clientLcbBuftm = down(linker, "iec_client_lcb_buftm", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, int.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_INT));
        /* 设置日志关联的数据集。找不到数据集则失败。正在记日志时不能改。 */
        clientLcbDatset = down(linker, "iec_client_lcb_datset", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER));
        /* 设置日志引用（记到哪本日志）。空串失败。正在记日志时不能改。 */
        clientLcbLogref = down(linker, "iec_client_lcb_logref", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER));
        /* 设置日志条目要带哪些可选字段（序号、时标等，8 位）。正在记日志时不能改。 */
        clientLcbOptflds = down(linker, "iec_client_lcb_optflds", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, int.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_INT));
        /* 预留控制块：非缓冲报告/单播采样值写 0 或 1；缓冲报告/定值组写剩余秒，0 表示释放。 */
        clientCbReserve = down(linker, "iec_client_cb_reserve", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, int.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_INT));
        /* 读预留状态。非缓冲报告/单播采样值写出 0 或 1；缓冲报告/定值组写出剩余秒，独占为 -1。 */
        clientCbReserved = down(linker, "iec_client_cb_reserved", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER));
        /* 读 GOOSE/采样值目的地址（网卡地址、优先级、虚拟局域网、应用标识）。item 是控制块名或已带 $DstAddress。 */
        clientReadPhyaddr = down(linker, "iec_client_read_phyaddr", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER));
        /* 写 GOOSE/采样值目的地址。PRIORITY 0–7，VLAN-ID 0–4095；GOOSE APPID 只能 0000–3FFF，采样值只能 4000–7FFF；越界返回 IEC_ERR_ARG。正在发布时不能改。组态改了配置版本加一。 */
        clientWritePhyaddr = down(linker, "iec_client_write_phyaddr", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, byte.class, short.class, short.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_CHAR, CLinker.C_SHORT, CLinker.C_SHORT));
        /* 读指定日志的全部条目到 buf。 */
        clientLogRead = down(linker, "iec_client_log_read", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, long.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_LONG_LONG));
        /* 读日志条目的 Journal 变量 MMS Data。 */
        clientLogVars = down(linker, "iec_client_log_vars", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, long.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_LONG_LONG, CLinker.C_POINTER));
        /* 只读指定条目标识之后的日志条目。 */
        clientLogAfter = down(linker, "iec_client_log_after", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, long.class, MemoryAddress.class, long.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_LONG_LONG, CLinker.C_POINTER, CLinker.C_LONG_LONG));
        /* initializeJournal。应答必须带且只能带一个删除条数。应答服务体只能带这个条数。 */
        clientLogClear = down(linker, "iec_client_log_clear", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER));
        /* reportJournalStatus。应答必须带且只能带一个 currentEntries 和一次 1 字节 mmsDeletable。 条数和 mmsDeletable 要穿过确认 PDU 和高位服务标签。应答服务体只能带这两项。 */
        clientLogStatus = down(linker, "iec_client_log_status", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER));
        /* GetServerDirectory(LOG)：MMS GetNameList 对象类 8。buf 每行一个日志名。 */
        clientLogNames = down(linker, "iec_client_log_names", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, long.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_LONG_LONG));
        /* GetLogicalDeviceDirectory：从命名变量列表抽出逻辑节点名。 */
        clientLnDir = down(linker, "iec_client_ln_dir", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, long.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_LONG_LONG));
        /* GetLogicalNodeDirectory。ln 是逻辑节点名；acsi 见 IEC_LN_*；buf 每行一个 MMS 名。ln 只能是 ISO 646 可打印字符。 */
        clientLnObjects = down(linker, "iec_client_ln_objects", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, int.class, MemoryAddress.class, long.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_INT, CLinker.C_POINTER, CLinker.C_LONG_LONG));
        /* 列出数据对象下的数据属性名。 */
        clientDataDir = down(linker, "iec_client_data_dir", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, long.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_LONG_LONG));
        /* GetAllDataValues：读该 LN 下各数据对象 MMS Data（不含报告/GOOSE/SVCB），依次排在 dst。 每个数据对象一条 AccessResult；成功结果必须是 MMS Data 标签。 */
        clientReadAll = down(linker, "iec_client_read_all", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, long.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_LONG_LONG, CLinker.C_POINTER));
        /* 列出该 LN 下各类控制块 MMS 名（GetLogicalNodeDirectory 的汇总）。 7-2 GetAllCBValues 要当前值，用 iec_client_all_cb_values。 */
        clientAllCb = down(linker, "iec_client_all_cb", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, long.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_LONG_LONG));
        /* GetAllCBValues：按控制块读出当前 MMS Data（RptEna/GoEna/SvEna 等），依次排在 dst。 */
        clientAllCbValues = down(linker, "iec_client_all_cb_values", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, long.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_LONG_LONG, CLinker.C_POINTER));
        /* QueryLogByTime。start_ms/stop_ms 是 Unix 秒，与条目时间转成的秒比较。 线上 rangeStart/rangeStop 必须是成对的 6 字节 BinaryTime。 */
        clientLogByTime = down(linker, "iec_client_log_by_time", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, int.class, int.class, MemoryAddress.class, long.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_INT, CLinker.C_INT, CLinker.C_POINTER, CLinker.C_LONG_LONG));
        /* 控制块 DatSet 第 index 个成员。GoCB / MSVCB / LCB 共用。 */
        clientDsRef = down(linker, "iec_client_ds_ref", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, int.class, MemoryAddress.class, long.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_INT, CLinker.C_POINTER, CLinker.C_LONG_LONG));
        /* 成员在 DatSet 里的序号，从 0 起。 */
        clientDsElement = down(linker, "iec_client_ds_element", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER));
        /* GetGoReference：gocb 是 LN$GO$控制块，index 从 0 起，buf 写出数据集成员 MMS 名。 */
        clientGooseRef = down(linker, "iec_client_goose_ref", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, int.class, MemoryAddress.class, long.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_INT, CLinker.C_POINTER, CLinker.C_LONG_LONG));
        /* GetGOOSEElementNumber：member 是数据集成员 MMS 名，index 写出从 0 起的序号。 */
        clientGooseElement = down(linker, "iec_client_goose_element", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER));
        /* GetMSVReference / GetUSVReference。svcb 是 LN$MS$ 或 LN$US$ 控制块。 */
        clientSvRef = down(linker, "iec_client_sv_ref", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, int.class, MemoryAddress.class, long.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_INT, CLinker.C_POINTER, CLinker.C_LONG_LONG));
        /* 取采样值数据集成员序号（GetMSVElementNumber / GetUSVElementNumber）。 */
        clientSvElement = down(linker, "iec_client_sv_element", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER));
        /* MMS Cancel：取消最近一次确认请求的 invoke。连接仍可用。无未完成请求时失败。 */
        clientCancel = down(linker, "iec_client_cancel", MethodType.methodType(int.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER));
        /* MMS Abort，对应 ACSI Abort。成功后连接不再发请求。 */
        clientAbort = down(linker, "iec_client_abort", MethodType.methodType(int.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER));
        /* MMS Conclude，对应 ACSI Release。成功后连接不再发请求。Conclude-Response 应为空。 */
        clientRelease = down(linker, "iec_client_release", MethodType.methodType(int.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER));
        /* 最近一次客户端错误文本。没有错误时是空串。 */
        clientLastError = down(linker, "iec_client_last_error", MethodType.methodType(MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_POINTER, CLinker.C_POINTER));
        /* 组以太网帧：目的/源 MAC、可选 VLAN、EtherType、9-2 头（APPID、长度、reserved1 仿真位）。 装不下返回 0。frame 输出。 */
        ethApdu = down(linker, "iec_eth_apdu", MethodType.methodType(long.class, MemoryAddress.class, long.class, MemoryAddress.class, MemoryAddress.class, int.class, byte.class, short.class, short.class, short.class, MemoryAddress.class, long.class, int.class), FunctionDescriptor.of(CLinker.C_LONG_LONG, CLinker.C_POINTER, CLinker.C_LONG_LONG, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_INT, CLinker.C_CHAR, CLinker.C_SHORT, CLinker.C_SHORT, CLinker.C_SHORT, CLinker.C_POINTER, CLinker.C_LONG_LONG, CLinker.C_INT));
        /* 同上，vlan_outer 非 0 时先打外层 802.1Q 再打内层（QinQ）。 */
        ethApduQinq = down(linker, "iec_eth_apdu_qinq", MethodType.methodType(long.class, MemoryAddress.class, long.class, MemoryAddress.class, MemoryAddress.class, int.class, byte.class, short.class, short.class, short.class, short.class, MemoryAddress.class, long.class, int.class), FunctionDescriptor.of(CLinker.C_LONG_LONG, CLinker.C_POINTER, CLinker.C_LONG_LONG, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_INT, CLinker.C_CHAR, CLinker.C_SHORT, CLinker.C_SHORT, CLinker.C_SHORT, CLinker.C_SHORT, CLinker.C_POINTER, CLinker.C_LONG_LONG, CLinker.C_INT));
        /* 跳过 MAC 和一层或两层 802.1Q（QinQ），核对以太网类型。*off 指向 9-2 头的 APPID。 对不上类型返回 -1。 */
        ethFind = down(linker, "iec_eth_find", MethodType.methodType(int.class, MemoryAddress.class, long.class, short.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_LONG_LONG, CLinker.C_SHORT, CLinker.C_POINTER));
        /* 跳过以太网头和 8 字节 9-2 头，得到 APDU。etype 为 IEC_ETH_GOOSE 或 IEC_ETH_SV。 9-2 长度必须覆盖 APDU。无签名时 Reserved1 只能是 0 或仿真位，Reserved2 必须是 0。 62351-6 扩展时 Reserved1 低 12 位是扩展长度，Reserved2 是头 CRC。 */
        ethApduBody = down(linker, "iec_eth_apdu_body", MethodType.methodType(int.class, MemoryAddress.class, long.class, short.class, MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_LONG_LONG, CLinker.C_SHORT, CLinker.C_POINTER, CLinker.C_POINTER));
        /* 读 9-2 头的 APPID 和 reserved1 仿真位。源 MAC 组播、长度不对则失败。 无签名时 Reserved1/Reserved2 仍按原规则；带 62351-6 扩展时核 CRC。仿真位认 0x0100 与 0x8000。 */
        eth92hdr = down(linker, "iec_eth_92hdr", MethodType.methodType(int.class, MemoryAddress.class, long.class, short.class, MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_LONG_LONG, CLinker.C_SHORT, CLinker.C_POINTER, CLinker.C_POINTER));
        /* 解析一层或两层 802.1Q。返回标签个数 0～2，失败 -1。 outer 第一层 VLAN-ID（QinQ 外层）；inner 第二层，只有一层时 inne。 */
        ethVlans = down(linker, "iec_eth_vlans", MethodType.methodType(int.class, MemoryAddress.class, long.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_LONG_LONG, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER));
        /* 解析最多两层 802.1Q 的完整 TCI（PCP 3 位 + DEI 1 位 + VID 12 位）。 没有该层则对应输出为 0。返回标签个数 0～2，失败 -1。outer/inner 可空。 */
        ethTci = down(linker, "iec_eth_tci", MethodType.methodType(int.class, MemoryAddress.class, long.class, MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_LONG_LONG, CLinker.C_POINTER, CLinker.C_POINTER));
        /* 取出目的/源 MAC（帧前 12 字节）。dst/src 可空。帧短于 12 字节返回 -1。 */
        ethMacs = down(linker, "iec_eth_macs", MethodType.methodType(int.class, MemoryAddress.class, long.class, MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_LONG_LONG, CLinker.C_POINTER, CLinker.C_POINTER));
        /* SCL 的 MAC-Address：AA-BB-… 或冒号分隔。失败返回 -1。 */
        parseMac = down(linker, "iec_parse_mac", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER));
        /* SCL 的 APPID：四位十六进制，可带 0x 前缀。失败返回 -1。 */
        parseAppid = down(linker, "iec_parse_appid", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER));
        /* 短名：Ed1、Ed2、Ed2.1、Ed2.2；未知返回空串。不要释放。 */
        editionName = down(linker, "iec_edition_name", MethodType.methodType(MemoryAddress.class, int.class), FunctionDescriptor.of(CLinker.C_POINTER, CLinker.C_INT));
        /* SCL 命名空间标签，如 IEC 61850-6:2007B4。未知返回空串。不要释放。 */
        editionNs = down(linker, "iec_edition_ns", MethodType.methodType(MemoryAddress.class, int.class), FunctionDescriptor.of(CLinker.C_POINTER, CLinker.C_INT));
        /* 由短名、数字或 2007B4 这类标签解析。不认识返回 -1。 接受 Ed1 / 1 / 2003 / Ed2.1 / 2.1 / 2007B4 / compat（compat 为 0）。 */
        editionFromName = down(linker, "iec_edition_from_name", MethodType.methodType(int.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER));
        /* 由 SCL 根元素 version/revision/release 推断（Header 文档版本不要传这里）。 version/revision/release 均可空。无法判断返回 0。 */
        editionFromScl = down(linker, "iec_edition_from_scl", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER));
        /* edition 为 0（兼容）或大于等于 need 时返回非 0。need 用 IEC_EDITION_2 / 2_1 等。 */
        editionAllows = down(linker, "iec_edition_allows", MethodType.methodType(int.class, int.class, int.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_INT, CLinker.C_INT));
        /* 该版本是否具备 feat（IEC_FEAT_*）。compat(0) 视为具备已实现的全部能力。 */
        editionHas = down(linker, "iec_edition_has", MethodType.methodType(int.class, int.class, int.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_INT, CLinker.C_INT));
        /* 功能短名，如 ResvTms。未知返回空串。 */
        editionFeatName = down(linker, "iec_edition_feat_name", MethodType.methodType(MemoryAddress.class, int.class), FunctionDescriptor.of(CLinker.C_POINTER, CLinker.C_INT));
        /* 该版本已实现能力清单，逗号分隔。静态串，不要释放。 */
        editionFeatures = down(linker, "iec_edition_features", MethodType.methodType(MemoryAddress.class, int.class), FunctionDescriptor.of(CLinker.C_POINTER, CLinker.C_INT));
        /* 本库当前最新通讯档，等于 IEC_EDITION_LATEST（Ed2.2）。 */
        editionLatest = down(linker, "iec_edition_latest", MethodType.methodType(int.class), FunctionDescriptor.of(CLinker.C_INT));
        /* 支持的通讯大版本个数：Ed1、Ed2、Ed2.1、Ed2.2（不含 compat）。 */
        editionCount = down(linker, "iec_edition_count", MethodType.methodType(int.class), FunctionDescriptor.of(CLinker.C_INT));
        /* 第 index 个大版本的数值。0=Ed1，1=Ed2，2=Ed2.1，3=Ed2.2。越界返回 -1。 */
        editionAt = down(linker, "iec_edition_at", MethodType.methodType(int.class, int.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_INT));
        /* 短名清单，逗号分隔：Ed1,Ed2,Ed2.1,Ed2.2。静态串，不要释放。 */
        editionNames = down(linker, "iec_edition_names", MethodType.methodType(MemoryAddress.class), FunctionDescriptor.of(CLinker.C_POINTER));
        /* 整套 8-1/9-2 是否向下兼容。61850 各大版不是，固定返回 0。 因此不能靠“填最新就能连旧装置”；空模型/新客户端仍默认最新档，对 Ed1 必须显式设短名。 */
        editionBackwardOk = down(linker, "iec_edition_backward_ok", MethodType.methodType(int.class), FunctionDescriptor.of(CLinker.C_INT));
        /* newer 的 MMS 可选属性是否覆盖 older（Ed2.1 与 Ed2.2 视为同一档）。 */
        editionMmsSuperset = down(linker, "iec_edition_mms_superset", MethodType.methodType(int.class, int.class, int.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_INT, CLinker.C_INT));
        /* GOOSE/SV 编码是否同一档：仅自身相等，或 Ed2.1↔Ed2.2。compat 视为可试。 */
        editionWireCompat = down(linker, "iec_edition_wire_compat", MethodType.methodType(int.class, int.class, int.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_INT, CLinker.C_INT));
    }

    private Native() {}

    /* 按操作系统选择库文件名，并用绝对路径加载，避免依赖进程的库搜索路径。 */
    private static void loadLibrary() {
        String env = System.getenv("IEC61850_LIB");
        String os = System.getProperty("os.name", "").toLowerCase();
        String file = os.contains("win") ? "libiec61850.dll"
                : os.contains("mac") ? "libiec61850.dylib"
                : "libiec61850.so";
        Path[] candidates = new Path[] {
                env == null || env.isEmpty() ? null : Path.of(env),
                Path.of("build", "bin", file).toAbsolutePath(),
                Path.of("..", "..", "build", "bin", file).toAbsolutePath()
        };
        for (Path path : candidates) {
            if (path != null && Files.isRegularFile(path)) {
                System.load(path.toString());
                return;
            }
        }
        throw new UnsatisfiedLinkError("找不到 " + file + "，先编译 C 库或设置 IEC61850_LIB");
    }

    private static MethodHandle down(CLinker linker, String name, MethodType type, FunctionDescriptor desc) {
        MemoryAddress symbol = SymbolLookup.loaderLookup().lookup(name)
                .orElseThrow(() -> new UnsatisfiedLinkError(name));
        return linker.downcallHandle(symbol, type, desc);
    }

    static void check(int rc) {
        if (rc != 0) {
            throw new IecException(text(strerror(rc)));
        }
    }

    static String text(MemoryAddress address) {
        if (address == null || address.equals(MemoryAddress.NULL)) {
            return "";
        }
        return CLinker.toJavaString(address);
    }

    /* 返回库版本静态字符串。 */
    static String version() {
        try {
            return text((MemoryAddress) version.invokeExact());
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    /* 把 IEC_ERR_* 译成短句（C 字符串指针）。 */
    static MemoryAddress strerror(int rc) {
        try {
            return (MemoryAddress) strerror.invokeExact(rc);
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    /* 创建空模型。 */
    static MemoryAddress modelCreate() {
        try {
            return (MemoryAddress) modelCreate.invokeExact();
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    /* 释放模型以及报告缓冲、日志和文件副本。 */
    static void modelDestroy(MemoryAddress model) {
        try {
            modelDestroy.invokeExact(model);
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    /* 从 SCL 文件装入模型。 */
    static int loadFile(MemoryAddress model, String path) {
        try (ResourceScope scope = ResourceScope.newConfinedScope()) {
            MemoryAddress cpath = CLinker.toCString(path, scope).address();
            return (int) loadFile.invokeExact(model, cpath);
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    /* 从 SCL 文件装入指定 IED 和 AccessPoint。ied/ap 可空表示第一个。 */
    static int loadFileIed(MemoryAddress model, String path, String ied, String ap) {
        try (ResourceScope scope = ResourceScope.newConfinedScope()) {
            MemoryAddress cpath = CLinker.toCString(path, scope).address();
            MemoryAddress cied = ied == null ? MemoryAddress.NULL : CLinker.toCString(ied, scope).address();
            MemoryAddress cap = ap == null ? MemoryAddress.NULL : CLinker.toCString(ap, scope).address();
            return (int) loadFileIed.invokeExact(model, cpath, cied, cap);
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    /* 装置侧改 GetServerStatus。 */
    static int setStatus(MemoryAddress model, int logical, int physical) {
        try {
            return (int) setStatus.invokeExact(model, logical, physical);
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    /* 逻辑设备个数（MMS 域名个数）。 */
    static int domainCount(MemoryAddress model) {
        try {
            return (int) domainCount.invokeExact(model);
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    /* 第 index 个 MMS 域名，从 0 起。 */
    static String domainName(MemoryAddress model, int index) {
        try {
            return text((MemoryAddress) domainName.invokeExact(model, index));
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    /* 指定逻辑设备下的逻辑节点个数。domain 可空表示第一个 LD。 */
    static int lnCount(MemoryAddress model, String domain) {
        try (ResourceScope scope = ResourceScope.newConfinedScope()) {
            MemoryAddress cdom = domain == null ? MemoryAddress.NULL : CLinker.toCString(domain, scope).address();
            return (int) lnCount.invokeExact(model, cdom);
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    /* 第 index 个逻辑节点。 */
    static MemoryAddress lnAt(MemoryAddress model, String domain, int index) {
        try (ResourceScope scope = ResourceScope.newConfinedScope()) {
            MemoryAddress cdom = domain == null ? MemoryAddress.NULL : CLinker.toCString(domain, scope).address();
            return (MemoryAddress) lnAt.invokeExact(model, cdom, index);
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    /* 指定逻辑设备下的数据集个数。domain 可空表示第一个 LD。 */
    static int datasetCount(MemoryAddress model, String domain) {
        try (ResourceScope scope = ResourceScope.newConfinedScope()) {
            MemoryAddress cdom = domain == null ? MemoryAddress.NULL : CLinker.toCString(domain, scope).address();
            return (int) datasetCount.invokeExact(model, cdom);
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    /* 第 index 个数据集 MMS 名。 */
    static String datasetItem(MemoryAddress model, String domain, int index) {
        try (ResourceScope scope = ResourceScope.newConfinedScope()) {
            MemoryAddress cdom = domain == null ? MemoryAddress.NULL : CLinker.toCString(domain, scope).address();
            MemorySegment buf = MemorySegment.allocateNative(160, scope);
            check((int) datasetItem.invokeExact(model, cdom, index, buf.address(), 160L));
            return text(buf.address());
        } catch (Throwable e) {
            if (e instanceof IecException) throw (IecException) e;
            throw new IecException(e.getMessage());
        }
    }

    /* 数据集成员个数。item 形如 LN$name。 */
    static int datasetMemberCount(MemoryAddress model, String domain, String item) {
        try (ResourceScope scope = ResourceScope.newConfinedScope()) {
            MemoryAddress cdom = domain == null ? MemoryAddress.NULL : CLinker.toCString(domain, scope).address();
            MemoryAddress citem = item == null ? MemoryAddress.NULL : CLinker.toCString(item, scope).address();
            return (int) datasetMemberCount.invokeExact(model, cdom, citem);
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    /* 第 index 个数据集成员节点。 */
    static MemoryAddress datasetMemberAt(MemoryAddress model, String domain, String item, int index) {
        try (ResourceScope scope = ResourceScope.newConfinedScope()) {
            MemoryAddress cdom = domain == null ? MemoryAddress.NULL : CLinker.toCString(domain, scope).address();
            MemoryAddress citem = item == null ? MemoryAddress.NULL : CLinker.toCString(item, scope).address();
            return (MemoryAddress) datasetMemberAt.invokeExact(model, cdom, citem, index);
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    /* 非 0 表示 CreateDataSet 建的可删数据集。 */
    static int datasetDynamic(MemoryAddress model, String domain, String item) {
        try (ResourceScope scope = ResourceScope.newConfinedScope()) {
            MemoryAddress cdom = domain == null ? MemoryAddress.NULL : CLinker.toCString(domain, scope).address();
            MemoryAddress citem = item == null ? MemoryAddress.NULL : CLinker.toCString(item, scope).address();
            return (int) datasetDynamic.invokeExact(model, cdom, citem);
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    /* 装置侧 CreateDataSet。members 是 MMS 成员名。 */
    static int datasetCreate(MemoryAddress model, String domain, String item, String[] members) {
        int nmem = members == null ? 0 : members.length;
        try (ResourceScope scope = ResourceScope.newConfinedScope()) {
            MemoryAddress cdom = domain == null ? MemoryAddress.NULL : CLinker.toCString(domain, scope).address();
            MemoryAddress citem = item == null ? MemoryAddress.NULL : CLinker.toCString(item, scope).address();
            MemoryAddress arr = MemoryAddress.NULL;
            if (nmem > 0) {
                long psz = CLinker.C_POINTER.byteSize();
                MemorySegment ptrs = MemorySegment.allocateNative(nmem * psz, scope);
                for (int i = 0; i < nmem; i++) {
                    MemoryAddress s = members[i] == null ? MemoryAddress.NULL : CLinker.toCString(members[i], scope).address();
                    MemoryAccess.setAddressAtIndex(ptrs, i, s);
                }
                arr = ptrs.address();
            }
            return (int) datasetCreate.invokeExact(model, cdom, citem, arr, nmem);
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    /* 装置侧 DeleteDataSet。只能删动态数据集。 */
    static int datasetDelete(MemoryAddress model, String domain, String item) {
        try (ResourceScope scope = ResourceScope.newConfinedScope()) {
            MemoryAddress cdom = domain == null ? MemoryAddress.NULL : CLinker.toCString(domain, scope).address();
            MemoryAddress citem = item == null ? MemoryAddress.NULL : CLinker.toCString(item, scope).address();
            return (int) datasetDelete.invokeExact(model, cdom, citem);
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    /* 装置侧改预配置数据集的成员。 */
    static int datasetModify(MemoryAddress model, String domain, String item, String[] members) {
        int nmem = members == null ? 0 : members.length;
        try (ResourceScope scope = ResourceScope.newConfinedScope()) {
            MemoryAddress cdom = domain == null ? MemoryAddress.NULL : CLinker.toCString(domain, scope).address();
            MemoryAddress citem = item == null ? MemoryAddress.NULL : CLinker.toCString(item, scope).address();
            MemoryAddress arr = MemoryAddress.NULL;
            if (nmem > 0) {
                long psz = CLinker.C_POINTER.byteSize();
                MemorySegment ptrs = MemorySegment.allocateNative(nmem * psz, scope);
                for (int i = 0; i < nmem; i++) {
                    MemoryAddress s = members[i] == null ? MemoryAddress.NULL : CLinker.toCString(members[i], scope).address();
                    MemoryAccess.setAddressAtIndex(ptrs, i, s);
                }
                arr = ptrs.address();
            }
            return (int) datasetModify.invokeExact(model, cdom, citem, arr, nmem);
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    /* 装置侧 GetDataSetValues。返回写出长度。 */
    static int datasetRead(MemoryAddress model, String domain, String item, byte[] dst) {
        try (ResourceScope scope = ResourceScope.newConfinedScope()) {
            MemoryAddress cdom = domain == null ? MemoryAddress.NULL : CLinker.toCString(domain, scope).address();
            MemoryAddress citem = item == null ? MemoryAddress.NULL : CLinker.toCString(item, scope).address();
            int cap = dst == null ? 0 : dst.length;
            MemorySegment buf = MemorySegment.allocateNative(cap < 1 ? 1 : cap, scope);
            MemorySegment out = MemorySegment.allocateNative(8, scope);
            int rc = (int) datasetRead.invokeExact(model, cdom, citem, buf.address(), (long) cap, out.address());
            if (rc == 0 && dst != null) {
                int n = (int) MemoryAccess.getLongAtOffset(out, 0);
                if (n > cap) n = cap;
                for (int i = 0; i < n; i++) dst[i] = MemoryAccess.getByteAtOffset(buf, i);
                return n;
            }
            return rc;
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    /* 装置侧 SetDataSetValues。 */
    static int datasetWrite(MemoryAddress model, String domain, String item, byte[] values) {
        try (ResourceScope scope = ResourceScope.newConfinedScope()) {
            MemoryAddress cdom = domain == null ? MemoryAddress.NULL : CLinker.toCString(domain, scope).address();
            MemoryAddress citem = item == null ? MemoryAddress.NULL : CLinker.toCString(item, scope).address();
            int n = values == null ? 0 : values.length;
            MemoryAddress p = MemoryAddress.NULL;
            if (n > 0) {
                MemorySegment buf = MemorySegment.allocateNative(n, scope);
                for (int i = 0; i < n; i++) MemoryAccess.setByteAtOffset(buf, i, values[i]);
                p = buf.address();
            }
            return (int) datasetWrite.invokeExact(model, cdom, citem, p, (long) n);
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    static String names(MemoryAddress model, String domain, int nameClass) {
        try (ResourceScope scope = ResourceScope.newConfinedScope()) {
            MemoryAddress cdom = domain == null ? MemoryAddress.NULL : CLinker.toCString(domain, scope).address();
            MemorySegment buf = MemorySegment.allocateNative(8192, scope);
            int rc = (int) modelNames.invokeExact(model, cdom, nameClass, buf.address(), 8192L);
            if (rc != 0) throw new IecException(text(strerror(rc)));
            return CLinker.toJavaString(buf.address());
        } catch (IecException e) {
            throw e;
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    static String serverDir(MemoryAddress model) {
        try (ResourceScope scope = ResourceScope.newConfinedScope()) {
            MemorySegment buf = MemorySegment.allocateNative(4096, scope);
            int rc = (int) serverDir.invokeExact(model, buf.address(), 4096L);
            if (rc != 0) throw new IecException(text(strerror(rc)));
            return CLinker.toJavaString(buf.address());
        } catch (IecException e) {
            throw e;
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    static String lnDir(MemoryAddress model, String domain) {
        try (ResourceScope scope = ResourceScope.newConfinedScope()) {
            MemoryAddress cdom = domain == null ? MemoryAddress.NULL : CLinker.toCString(domain, scope).address();
            MemorySegment buf = MemorySegment.allocateNative(4096, scope);
            int rc = (int) lnDir.invokeExact(model, cdom, buf.address(), 4096L);
            if (rc != 0) throw new IecException(text(strerror(rc)));
            return CLinker.toJavaString(buf.address());
        } catch (IecException e) {
            throw e;
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    static String dataDef(MemoryAddress model, String domain, String item) {
        try (ResourceScope scope = ResourceScope.newConfinedScope()) {
            MemoryAddress cdom = domain == null ? MemoryAddress.NULL : CLinker.toCString(domain, scope).address();
            MemoryAddress citem = item == null ? MemoryAddress.NULL : CLinker.toCString(item, scope).address();
            MemorySegment buf = MemorySegment.allocateNative(64, scope);
            int rc = (int) dataDef.invokeExact(model, cdom, citem, buf.address(), 64L);
            if (rc != 0) throw new IecException(text(strerror(rc)));
            return CLinker.toJavaString(buf.address());
        } catch (IecException e) {
            throw e;
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    static int dataRead(MemoryAddress model, String domain, String item, byte[] dst) {
        try (ResourceScope scope = ResourceScope.newConfinedScope()) {
            MemoryAddress cdom = domain == null ? MemoryAddress.NULL : CLinker.toCString(domain, scope).address();
            MemoryAddress citem = item == null ? MemoryAddress.NULL : CLinker.toCString(item, scope).address();
            int cap = dst == null ? 0 : dst.length;
            MemorySegment buf = MemorySegment.allocateNative(cap == 0 ? 1 : cap, scope);
            MemorySegment out = MemorySegment.allocateNative(8, scope);
            int rc = (int) dataRead.invokeExact(model, cdom, citem, buf.address(), (long) cap, out.address());
            if (rc == 0 && dst != null) {
                int n = (int) MemoryAccess.getLongAtOffset(out, 0);
                if (n > cap) n = cap;
                for (int i = 0; i < n; i++) dst[i] = MemoryAccess.getByteAtOffset(buf, i);
                return n;
            }
            return rc;
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    static int dataWrite(MemoryAddress model, String domain, String item, byte[] values) {
        try (ResourceScope scope = ResourceScope.newConfinedScope()) {
            MemoryAddress cdom = domain == null ? MemoryAddress.NULL : CLinker.toCString(domain, scope).address();
            MemoryAddress citem = item == null ? MemoryAddress.NULL : CLinker.toCString(item, scope).address();
            int n = values == null ? 0 : values.length;
            MemoryAddress p = MemoryAddress.NULL;
            if (n > 0) {
                MemorySegment buf = MemorySegment.allocateNative(n, scope);
                for (int i = 0; i < n; i++) MemoryAccess.setByteAtOffset(buf, i, values[i]);
                p = buf.address();
            }
            return (int) dataWrite.invokeExact(model, cdom, citem, p, (long) n);
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    static int readAll(MemoryAddress model, String domain, String ln, byte[] dst) {
        try (ResourceScope scope = ResourceScope.newConfinedScope()) {
            MemoryAddress cdom = domain == null ? MemoryAddress.NULL : CLinker.toCString(domain, scope).address();
            MemoryAddress cln = ln == null ? MemoryAddress.NULL : CLinker.toCString(ln, scope).address();
            int cap = dst == null ? 0 : dst.length;
            MemorySegment buf = MemorySegment.allocateNative(cap == 0 ? 1 : cap, scope);
            MemorySegment out = MemorySegment.allocateNative(8, scope);
            int rc = (int) readAll.invokeExact(model, cdom, cln, buf.address(), (long) cap, out.address());
            if (rc == 0 && dst != null) {
                int n = (int) MemoryAccess.getLongAtOffset(out, 0);
                if (n > cap) n = cap;
                for (int i = 0; i < n; i++) dst[i] = MemoryAccess.getByteAtOffset(buf, i);
                return n;
            }
            return rc;
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    static int controlCount(MemoryAddress model) {
        try {
            return (int) controlCount.invokeExact(model);
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    static int controlRemainMs(MemoryAddress model, String ref) {
        try (ResourceScope scope = ResourceScope.newConfinedScope()) {
            MemoryAddress cref = ref == null ? MemoryAddress.NULL : CLinker.toCString(ref, scope).address();
            return (int) controlRemainMs.invokeExact(model, cref);
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    static int controlTimed(MemoryAddress model, String ref) {
        try (ResourceScope scope = ResourceScope.newConfinedScope()) {
            MemoryAddress cref = ref == null ? MemoryAddress.NULL : CLinker.toCString(ref, scope).address();
            MemorySegment pending = MemorySegment.allocateNative(4, scope);
            int rc = (int) controlTimed.invokeExact(model, cref, pending.address());
            if (rc != 0) throw new IecException(text(strerror(rc)));
            return MemoryAccess.getIntAtOffset(pending, 0);
        } catch (IecException e) {
            throw e;
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    static int controlTimedRemainS(MemoryAddress model, String ref) {
        try (ResourceScope scope = ResourceScope.newConfinedScope()) {
            MemoryAddress cref = ref == null ? MemoryAddress.NULL : CLinker.toCString(ref, scope).address();
            return (int) controlTimedRemainS.invokeExact(model, cref);
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    static int controlModel(MemoryAddress model, String ref) {
        try (ResourceScope scope = ResourceScope.newConfinedScope()) {
            MemoryAddress cref = ref == null ? MemoryAddress.NULL : CLinker.toCString(ref, scope).address();
            MemorySegment cm = MemorySegment.allocateNative(4, scope);
            int rc = (int) controlModel.invokeExact(model, cref, cm.address());
            if (rc != 0) throw new IecException(text(strerror(rc)));
            return MemoryAccess.getIntAtOffset(cm, 0);
        } catch (IecException e) {
            throw e;
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    static int nodeSubOn(MemoryAddress node) {
        try {
            return (int) nodeSubOn.invokeExact(node);
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    static int nodeSubQuality(MemoryAddress node) {
        try (ResourceScope scope = ResourceScope.newConfinedScope()) {
            MemorySegment q = MemorySegment.allocateNative(2, scope);
            int rc = (int) nodeSubQuality.invokeExact(node, q.address());
            if (rc != 0) throw new IecException(text(strerror(rc)));
            return Short.toUnsignedInt(MemoryAccess.getShortAtOffset(q, 0));
        } catch (IecException e) {
            throw e;
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    static int fileObtain(MemoryAddress model, String source, String dest) {
        try (ResourceScope scope = ResourceScope.newConfinedScope()) {
            MemoryAddress cs = source == null ? MemoryAddress.NULL : CLinker.toCString(source, scope).address();
            MemoryAddress cd = dest == null ? MemoryAddress.NULL : CLinker.toCString(dest, scope).address();
            return (int) fileObtain.invokeExact(model, cs, cd);
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    static int setFileChunk(MemoryAddress model, long n) {
        try {
            return (int) setFileChunk.invokeExact(model, n);
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    static long fileChunk(MemoryAddress model) {
        try {
            return (long) fileChunk.invokeExact(model);
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    static int setObtainQueue(MemoryAddress model, int on) {
        try {
            return (int) setObtainQueue.invokeExact(model, on);
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    static int obtainQueue(MemoryAddress model) {
        try {
            return (int) obtainQueue.invokeExact(model);
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    static String identify(MemoryAddress model) {
        try (ResourceScope scope = ResourceScope.newConfinedScope()) {
            MemorySegment vendor = MemorySegment.allocateNative(64, scope);
            MemorySegment mdl = MemorySegment.allocateNative(64, scope);
            MemorySegment rev = MemorySegment.allocateNative(80, scope);
            int rc = (int) identify.invokeExact(model, vendor.address(), 64L, mdl.address(), 64L, rev.address(), 80L);
            if (rc != 0) throw new IecException(text(strerror(rc)));
            return CLinker.toJavaString(vendor.address()) + "/" + CLinker.toJavaString(mdl.address()) + "/" + CLinker.toJavaString(rev.address());
        } catch (IecException e) {
            throw e;
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    static int status(MemoryAddress model) {
        try (ResourceScope scope = ResourceScope.newConfinedScope()) {
            MemorySegment logical = MemorySegment.allocateNative(4, scope);
            MemorySegment physical = MemorySegment.allocateNative(4, scope);
            return (int) status.invokeExact(model, logical.address(), physical.address());
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    static String gooseRef(MemoryAddress model, String domain, String gocb, int index) {
        try (ResourceScope scope = ResourceScope.newConfinedScope()) {
            MemoryAddress cdom = domain == null ? MemoryAddress.NULL : CLinker.toCString(domain, scope).address();
            MemoryAddress cg = gocb == null ? MemoryAddress.NULL : CLinker.toCString(gocb, scope).address();
            MemorySegment buf = MemorySegment.allocateNative(160, scope);
            int rc = (int) gooseRef.invokeExact(model, cdom, cg, index, buf.address(), 160L);
            if (rc != 0) throw new IecException(text(strerror(rc)));
            return CLinker.toJavaString(buf.address());
        } catch (IecException e) {
            throw e;
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    static String svRef(MemoryAddress model, String domain, String svcb, int index) {
        try (ResourceScope scope = ResourceScope.newConfinedScope()) {
            MemoryAddress cdom = domain == null ? MemoryAddress.NULL : CLinker.toCString(domain, scope).address();
            MemoryAddress cs = svcb == null ? MemoryAddress.NULL : CLinker.toCString(svcb, scope).address();
            MemorySegment buf = MemorySegment.allocateNative(160, scope);
            int rc = (int) svRef.invokeExact(model, cdom, cs, index, buf.address(), 160L);
            if (rc != 0) throw new IecException(text(strerror(rc)));
            return CLinker.toJavaString(buf.address());
        } catch (IecException e) {
            throw e;
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    static int logStatus(MemoryAddress model, String name) {
        try (ResourceScope scope = ResourceScope.newConfinedScope()) {
            MemoryAddress cname = name == null ? MemoryAddress.NULL : CLinker.toCString(name, scope).address();
            MemorySegment n = MemorySegment.allocateNative(4, scope);
            int rc = (int) logStatus.invokeExact(model, cname, n.address());
            if (rc != 0) throw new IecException(text(strerror(rc)));
            return MemoryAccess.getIntAtOffset(n, 0);
        } catch (IecException e) {
            throw e;
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    static String logRead(MemoryAddress model, String name) {
        try (ResourceScope scope = ResourceScope.newConfinedScope()) {
            MemoryAddress cname = name == null ? MemoryAddress.NULL : CLinker.toCString(name, scope).address();
            MemorySegment buf = MemorySegment.allocateNative(4096, scope);
            int rc = (int) logRead.invokeExact(model, cname, buf.address(), 4096L);
            if (rc != 0) throw new IecException(text(strerror(rc)));
            return CLinker.toJavaString(buf.address());
        } catch (IecException e) {
            throw e;
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    static String logNames(MemoryAddress model) {
        try (ResourceScope scope = ResourceScope.newConfinedScope()) {
            MemorySegment buf = MemorySegment.allocateNative(4096, scope);
            int rc = (int) logNames.invokeExact(model, buf.address(), 4096L);
            if (rc != 0) throw new IecException(text(strerror(rc)));
            return CLinker.toJavaString(buf.address());
        } catch (IecException e) {
            throw e;
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    static int logClear(MemoryAddress model, String name) {
        try (ResourceScope scope = ResourceScope.newConfinedScope()) {
            MemoryAddress cname = name == null ? MemoryAddress.NULL : CLinker.toCString(name, scope).address();
            return (int) logClear.invokeExact(model, cname);
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    static int fileCount(MemoryAddress model) {
        try {
            return (int) fileCount.invokeExact(model);
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    static String fileDir(MemoryAddress model) {
        try (ResourceScope scope = ResourceScope.newConfinedScope()) {
            MemorySegment buf = MemorySegment.allocateNative(4096, scope);
            int rc = (int) fileDir.invokeExact(model, buf.address(), 4096L);
            if (rc != 0) throw new IecException(text(strerror(rc)));
            return CLinker.toJavaString(buf.address());
        } catch (IecException e) {
            throw e;
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    /* 按 ref（domain/LN.DO.DA）查找节点。 */
    static MemoryAddress find(MemoryAddress model, String ref) {
        try (ResourceScope scope = ResourceScope.newConfinedScope()) {
            MemoryAddress cref = CLinker.toCString(ref, scope).address();
            return (MemoryAddress) find.invokeExact(model, cref);
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    /* 写布尔叶子。 */
    static int setBool(MemoryAddress node, int value) {
        try {
            return (int) setBool.invokeExact(node, value);
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    /* 读布尔叶子，返回 0/1。 */
    static int getBool(MemoryAddress node) {
        try (ResourceScope scope = ResourceScope.newConfinedScope()) {
            MemorySegment box = MemorySegment.allocateNative(4, scope);
            check((int) getBool.invokeExact(node, box.address()));
            return MemoryAccess.getInt(box);
        } catch (IecException e) {
            throw e;
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    /* 写浮点叶子。 */
    static int setFloat(MemoryAddress node, float value) {
        try {
            return (int) setFloat.invokeExact(node, value);
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    /* 读浮点叶子。 */
    static float getFloat(MemoryAddress node) {
        try (ResourceScope scope = ResourceScope.newConfinedScope()) {
            MemorySegment box = MemorySegment.allocateNative(4, scope);
            check((int) getFloat.invokeExact(node, box.address()));
            return MemoryAccess.getFloat(box);
        } catch (IecException e) {
            throw e;
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    /* 模型里报告控制块实例个数。 */
    static int reportCount(MemoryAddress model) {
        try {
            return (int) reportCount.invokeExact(model);
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    /* 第 index 个报告实例的 RptID。 */
    static String reportId(MemoryAddress model, int index) {
        try {
            return text((MemoryAddress) reportId.invokeExact(model, index));
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    /* 第 index 个报告实例的 MMS 名。 */
    static String reportItem(MemoryAddress model, int index) {
        try (ResourceScope scope = ResourceScope.newConfinedScope()) {
            MemorySegment buf = MemorySegment.allocateNative(160, scope);
            check((int) reportItem.invokeExact(model, index, buf.address(), 160L));
            return text(buf.address());
        } catch (Throwable e) {
            if (e instanceof IecException) throw (IecException) e;
            throw new IecException(e.getMessage());
        }
    }

    /* 第 index 个报告实例的 DatSet。 */
    static String reportDatset(MemoryAddress model, int index) {
        try {
            return text((MemoryAddress) reportDatset.invokeExact(model, index));
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    /* 第 index 个报告实例的 ConfRev。 */
    static int reportConfRev(MemoryAddress model, int index) {
        try {
            return (int) reportConfRev.invokeExact(model, index);
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    /* 第 index 个报告实例是否已使能。 */
    static int reportEnabled(MemoryAddress model, int index) {
        try {
            return (int) reportEnabled.invokeExact(model, index);
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    /* 装置侧读第 index 个报告实例当前各属性。info 指向 IecRcbInfo。 */
    static int reportInfo(MemoryAddress model, int index, MemoryAddress info) {
        try {
            return (int) reportInfo.invokeExact(model, index, info);
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    static int reportSetOptflds(MemoryAddress model, int index, int bits) {
        try {
            return (int) reportSetOptflds.invokeExact(model, index, bits);
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    static int reportSetTrgops(MemoryAddress model, int index, int bits) {
        try {
            return (int) reportSetTrgops.invokeExact(model, index, bits);
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    static int reportSetBuftm(MemoryAddress model, int index, int ms) {
        try {
            return (int) reportSetBuftm.invokeExact(model, index, ms);
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    static int reportSetIntgpd(MemoryAddress model, int index, int ms) {
        try {
            return (int) reportSetIntgpd.invokeExact(model, index, ms);
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    static int reportSetRptid(MemoryAddress model, int index, String rptid) {
        try (ResourceScope scope = ResourceScope.newConfinedScope()) {
            MemoryAddress c = CLinker.toCString(rptid, scope).address();
            return (int) reportSetRptid.invokeExact(model, index, c);
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    static int reportSetDatset(MemoryAddress model, int index, String datset) {
        try (ResourceScope scope = ResourceScope.newConfinedScope()) {
            MemoryAddress c = datset == null ? MemoryAddress.NULL : CLinker.toCString(datset, scope).address();
            return (int) reportSetDatset.invokeExact(model, index, c);
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    static int reportReserve(MemoryAddress model, int index, int resvTms, int clientId) {
        try {
            return (int) reportReserve.invokeExact(model, index, resvTms, clientId);
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    static int reportReserved(MemoryAddress model, int index) {
        try (ResourceScope scope = ResourceScope.newConfinedScope()) {
            MemorySegment box = MemorySegment.allocateNative(4, scope);
            check((int) reportReserved.invokeExact(model, index, box.address()));
            return MemoryAccess.getInt(box);
        } catch (IecException e) {
            throw e;
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    /* 模型里 GOOSE 控制块个数。 */
    static int gooseCount(MemoryAddress model) {
        try {
            return (int) gooseCount.invokeExact(model);
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    /* 第 index 个 GoCB 的 GoID。 */
    static String gooseId(MemoryAddress model, int index) {
        try {
            return text((MemoryAddress) gooseId.invokeExact(model, index));
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    /* 第 index 个 GoCB 的 MMS 名。 */
    static String gooseItem(MemoryAddress model, int index) {
        try (ResourceScope scope = ResourceScope.newConfinedScope()) {
            MemorySegment buf = MemorySegment.allocateNative(160, scope);
            check((int) gooseItem.invokeExact(model, index, buf.address(), 160L));
            return text(buf.address());
        } catch (Throwable e) {
            if (e instanceof IecException) throw (IecException) e;
            throw new IecException(e.getMessage());
        }
    }

    /* 第 index 个 GoCB 的 DatSet。 */
    static String gooseDatset(MemoryAddress model, int index) {
        try {
            return text((MemoryAddress) gooseDatset.invokeExact(model, index));
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    /* 第 index 个 GoCB 的 ConfRev。 */
    static int gooseConfRev(MemoryAddress model, int index) {
        try {
            return (int) gooseConfRev.invokeExact(model, index);
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    /* 第 index 个 GoCB 是否正在发布。 */
    static int gooseEnabled(MemoryAddress model, int index) {
        try {
            return (int) gooseEnabled.invokeExact(model, index);
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    /* 第 index 个 GoCB 当前 stNum。 */
    static int gooseStNum(MemoryAddress model, int index) {
        try {
            return (int) gooseStNum.invokeExact(model, index);
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    /* 第 index 个 GoCB 当前 sqNum。 */
    static int gooseSqNum(MemoryAddress model, int index) {
        try {
            return (int) gooseSqNum.invokeExact(model, index);
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    /* 装置侧读第 index 个 GoCB 当前各属性。info 指向 IecGoCbInfo。 */
    static int gooseInfo(MemoryAddress model, int index, MemoryAddress info) {
        try {
            return (int) gooseInfo.invokeExact(model, index, info);
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    static int gooseSetMinMs(MemoryAddress model, int index, int ms) {
        try {
            return (int) gooseSetMinMs.invokeExact(model, index, ms);
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    static int gooseSetMaxMs(MemoryAddress model, int index, int ms) {
        try {
            return (int) gooseSetMaxMs.invokeExact(model, index, ms);
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    static int gooseSetId(MemoryAddress model, int index, String goid) {
        try (ResourceScope scope = ResourceScope.newConfinedScope()) {
            MemoryAddress c = CLinker.toCString(goid, scope).address();
            return (int) gooseSetId.invokeExact(model, index, c);
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    static int gooseSetDatset(MemoryAddress model, int index, String datset) {
        try (ResourceScope scope = ResourceScope.newConfinedScope()) {
            MemoryAddress c = datset == null ? MemoryAddress.NULL : CLinker.toCString(datset, scope).address();
            return (int) gooseSetDatset.invokeExact(model, index, c);
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    /* 模型里采样值控制块个数。 */
    static int svCount(MemoryAddress model) {
        try {
            return (int) svCount.invokeExact(model);
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    /* 第 index 个 SvCB 的 svID。 */
    static String svId(MemoryAddress model, int index) {
        try {
            return text((MemoryAddress) svId.invokeExact(model, index));
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    /* 第 index 个 SvCB 的 MMS 名。 */
    static String svItem(MemoryAddress model, int index) {
        try (ResourceScope scope = ResourceScope.newConfinedScope()) {
            MemorySegment buf = MemorySegment.allocateNative(160, scope);
            check((int) svItem.invokeExact(model, index, buf.address(), 160L));
            return text(buf.address());
        } catch (Throwable e) {
            if (e instanceof IecException) throw (IecException) e;
            throw new IecException(e.getMessage());
        }
    }

    /* 第 index 个 SvCB 的 DatSet。 */
    static String svDatset(MemoryAddress model, int index) {
        try {
            return text((MemoryAddress) svDatset.invokeExact(model, index));
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    /* 第 index 个 SvCB 的 ConfRev。 */
    static int svConfRev(MemoryAddress model, int index) {
        try {
            return (int) svConfRev.invokeExact(model, index);
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    /* 第 index 个 SvCB 是否正在发布。 */
    static int svEnabled(MemoryAddress model, int index) {
        try {
            return (int) svEnabled.invokeExact(model, index);
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    /* 第 index 个 SvCB 当前 smpCnt。 */
    static int svSmpCnt(MemoryAddress model, int index) {
        try {
            return (int) svSmpCnt.invokeExact(model, index);
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    /* 第 index 个 SvCB 的 SmpRate。 */
    static int svSmpRate(MemoryAddress model, int index) {
        try {
            return (int) svSmpRate.invokeExact(model, index);
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    /* 第 index 个 SvCB 的 SmpMod。 */
    static int svSmpMod(MemoryAddress model, int index) {
        try {
            return (int) svSmpMod.invokeExact(model, index);
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    /* 第 index 个 SvCB 的 noASDU。 */
    static int svNoasdu(MemoryAddress model, int index) {
        try {
            return (int) svNoasdu.invokeExact(model, index);
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    /* 装置侧读第 index 个 SvCB 当前各属性。info 指向 IecSvCbInfo。 */
    static int svInfo(MemoryAddress model, int index, MemoryAddress info) {
        try {
            return (int) svInfo.invokeExact(model, index, info);
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    static int svSetSmpRate(MemoryAddress model, int index, int rate) {
        try {
            return (int) svSetSmpRate.invokeExact(model, index, rate);
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    static int svSetId(MemoryAddress model, int index, String svid) {
        try (ResourceScope scope = ResourceScope.newConfinedScope()) {
            MemoryAddress c = CLinker.toCString(svid, scope).address();
            return (int) svSetId.invokeExact(model, index, c);
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    static int svSetSmpMod(MemoryAddress model, int index, int mod) {
        try {
            return (int) svSetSmpMod.invokeExact(model, index, mod);
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    static int svSetSmpSynch(MemoryAddress model, int index, int synch) {
        try {
            return (int) svSetSmpSynch.invokeExact(model, index, synch);
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    static int svSetDatset(MemoryAddress model, int index, String datset) {
        try (ResourceScope scope = ResourceScope.newConfinedScope()) {
            MemoryAddress c = datset == null ? MemoryAddress.NULL : CLinker.toCString(datset, scope).address();
            return (int) svSetDatset.invokeExact(model, index, c);
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    static int svReserve(MemoryAddress model, int index, int on, int clientId) {
        try {
            return (int) svReserve.invokeExact(model, index, on, clientId);
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    static int svReserved(MemoryAddress model, int index) {
        try (ResourceScope scope = ResourceScope.newConfinedScope()) {
            MemorySegment box = MemorySegment.allocateNative(4, scope);
            check((int) svReserved.invokeExact(model, index, box.address()));
            return MemoryAccess.getInt(box);
        } catch (IecException e) {
            throw e;
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    /* 模型里日志控制块个数。 */
    static int lcbCount(MemoryAddress model) {
        try {
            return (int) lcbCount.invokeExact(model);
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    /* 第 index 个 LCB 的 LogRef。 */
    static String lcbId(MemoryAddress model, int index) {
        try {
            return text((MemoryAddress) lcbId.invokeExact(model, index));
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    /* 第 index 个 LCB 的 MMS 名。 */
    static String lcbItem(MemoryAddress model, int index) {
        try (ResourceScope scope = ResourceScope.newConfinedScope()) {
            MemorySegment buf = MemorySegment.allocateNative(160, scope);
            check((int) lcbItem.invokeExact(model, index, buf.address(), 160L));
            return text(buf.address());
        } catch (Throwable e) {
            if (e instanceof IecException) throw (IecException) e;
            throw new IecException(e.getMessage());
        }
    }

    /* 第 index 个 LCB 的 DatSet。 */
    static String lcbDatset(MemoryAddress model, int index) {
        try {
            return text((MemoryAddress) lcbDatset.invokeExact(model, index));
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    /* 第 index 个 LCB 是否记日志。 */
    static int lcbEnabled(MemoryAddress model, int index) {
        try {
            return (int) lcbEnabled.invokeExact(model, index);
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    /* 装置侧打开或关闭日志记录。 */
    static int lcbEnable(MemoryAddress model, int index, int enabled) {
        try {
            return (int) lcbEnable.invokeExact(model, index, enabled);
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    /* 装置侧读第 index 个 LCB 当前各属性。info 指向 IecLcbInfo。 */
    static int lcbInfo(MemoryAddress model, int index, MemoryAddress info) {
        try {
            return (int) lcbInfo.invokeExact(model, index, info);
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    static int lcbSetTrgops(MemoryAddress model, int index, int bits) {
        try {
            return (int) lcbSetTrgops.invokeExact(model, index, bits);
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    static int lcbSetIntgpd(MemoryAddress model, int index, int ms) {
        try {
            return (int) lcbSetIntgpd.invokeExact(model, index, ms);
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    static int lcbSetBuftm(MemoryAddress model, int index, int ms) {
        try {
            return (int) lcbSetBuftm.invokeExact(model, index, ms);
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    static int lcbSetDatset(MemoryAddress model, int index, String datset) {
        try (ResourceScope scope = ResourceScope.newConfinedScope()) {
            MemoryAddress c = datset == null ? MemoryAddress.NULL : CLinker.toCString(datset, scope).address();
            return (int) lcbSetDatset.invokeExact(model, index, c);
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    static int lcbSetLogref(MemoryAddress model, int index, String logref) {
        try (ResourceScope scope = ResourceScope.newConfinedScope()) {
            MemoryAddress c = CLinker.toCString(logref, scope).address();
            return (int) lcbSetLogref.invokeExact(model, index, c);
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    static int lcbSetOptflds(MemoryAddress model, int index, int bits) {
        try {
            return (int) lcbSetOptflds.invokeExact(model, index, bits);
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    /* 装置侧读定值组控制块当前各属性。info 指向 IecSgCbInfo。 */
    static int sgcbInfo(MemoryAddress model, MemoryAddress info) {
        try {
            return (int) sgcbInfo.invokeExact(model, info);
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    /* 按模型创建 MMS 服务端。 */
    static MemoryAddress serverCreate(MemoryAddress model) {
        try {
            return (MemoryAddress) serverCreate.invokeExact(model);
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    /* 关闭监听并释放服务端。 */
    static void serverDestroy(MemoryAddress server) {
        try {
            serverDestroy.invokeExact(server);
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    /* 绑定 IP/端口开始监听。 */
    static int serverListen(MemoryAddress server, String ip, short port) {
        try (ResourceScope scope = ResourceScope.newConfinedScope()) {
            MemoryAddress cip = CLinker.toCString(ip, scope).address();
            return (int) serverListen.invokeExact(server, cip, port);
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    /* 读实际监听端口。 */
    static int serverPort(MemoryAddress server) {
        try {
            return Short.toUnsignedInt((short) serverPort.invokeExact(server));
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    /* 在调用线程处理一次套接字事件。 */
    static int serverPoll(MemoryAddress server, int timeoutMs) {
        try {
            return (int) serverPoll.invokeExact(server, timeoutMs);
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    static int serverSetNonblock(MemoryAddress server, int on) {
        try {
            return (int) serverSetNonblock.invokeExact(server, on);
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    static int serverNonblock(MemoryAddress server) {
        try {
            return (int) serverNonblock.invokeExact(server);
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    /* 服务端主动 Abort。connId 为 0 表示全部已关联连接。 */
    static int serverAbort(MemoryAddress server, int connId) {
        try {
            return (int) serverAbort.invokeExact(server, connId);
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    /* 请求停止 poll 循环。 */
    static void serverStop(MemoryAddress server) {
        try {
            serverStop.invokeExact(server);
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    /* 服务端是否仍在运行。 */
    static int serverRunning(MemoryAddress server) {
        try {
            return (int) serverRunning.invokeExact(server);
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    /* 创建 MMS 客户端。 */
    static MemoryAddress clientCreate() {
        try {
            return (MemoryAddress) clientCreate.invokeExact();
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    /* 关闭连接并释放客户端。 */
    static void clientDestroy(MemoryAddress client) {
        try {
            clientDestroy.invokeExact(client);
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    /* 完成 COTP 和 MMS 关联。 */
    static int clientConnect(MemoryAddress client, String host, short port, int timeoutMs) {
        try (ResourceScope scope = ResourceScope.newConfinedScope()) {
            MemoryAddress chost = CLinker.toCString(host, scope).address();
            return (int) clientConnect.invokeExact(client, chost, port, timeoutMs);
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    /* 发出读请求但不收响应。 */
    static int clientPostRead(MemoryAddress client, String domain, String item) {
        try (ResourceScope scope = ResourceScope.newConfinedScope()) {
            MemoryAddress cdomain = CLinker.toCString(domain, scope).address();
            MemoryAddress citem = CLinker.toCString(item, scope).address();
            return (int) clientPostRead.invokeExact(client, cdomain, citem);
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    /* 发出写请求但不收响应。val 是一条 MMS Data。 */
    static int clientPostWrite(MemoryAddress client, String domain, String item, byte[] val) {
        try (ResourceScope scope = ResourceScope.newConfinedScope()) {
            MemoryAddress cdomain = CLinker.toCString(domain, scope).address();
            MemoryAddress citem = CLinker.toCString(item, scope).address();
            MemorySegment buf = MemorySegment.allocateNative(val.length, scope);
            for (int i = 0; i < val.length; i++) {
                MemoryAccess.setByteAtOffset(buf, i, val[i]);
            }
            return (int) clientPostWrite.invokeExact(client, cdomain, citem, buf.address(), (long) val.length);
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    /* 收取一条 MMS PDU。 */
    static byte[] clientWaitMms(MemoryAddress client) {
        try (ResourceScope scope = ResourceScope.newConfinedScope()) {
            MemorySegment resp = MemorySegment.allocateNative(65536, scope);
            MemorySegment outLen = MemorySegment.allocateNative(8, scope);
            check((int) clientWaitMms.invokeExact(client, resp.address(), 65536L, outLen.address()));
            int n = (int) MemoryAccess.getLongAtOffset(outLen, 0);
            byte[] data = new byte[n];
            for (int i = 0; i < n; i++) {
                data[i] = MemoryAccess.getByteAtOffset(resp, i);
            }
            return data;
        } catch (IecException e) {
            throw e;
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    static int clientSetNonblock(MemoryAddress client, int on) {
        try {
            return (int) clientSetNonblock.invokeExact(client, on);
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    static int clientNonblock(MemoryAddress client) {
        try {
            return (int) clientNonblock.invokeExact(client);
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    static int clientPoll(MemoryAddress client, int timeoutMs) {
        try {
            return (int) clientPoll.invokeExact(client, timeoutMs);
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    /* 关闭连接，不释放客户端对象。 */
    static void clientClose(MemoryAddress client) {
        try {
            clientClose.invokeExact(client);
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    /* 读 MMS 布尔叶子，返回 0/1。 */
    static int clientReadBool(MemoryAddress client, String domain, String item) {
        try (ResourceScope scope = ResourceScope.newConfinedScope()) {
            MemoryAddress cdomain = CLinker.toCString(domain, scope).address();
            MemoryAddress citem = CLinker.toCString(item, scope).address();
            MemorySegment box = MemorySegment.allocateNative(4, scope);
            check((int) clientReadBool.invokeExact(client, cdomain, citem, box.address()));
            return MemoryAccess.getInt(box);
        } catch (IecException e) {
            throw e;
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    /* 写 MMS 布尔叶子。 */
    static int clientWriteBool(MemoryAddress client, String domain, String item, int value) {
        try (ResourceScope scope = ResourceScope.newConfinedScope()) {
            MemoryAddress cdomain = CLinker.toCString(domain, scope).address();
            MemoryAddress citem = CLinker.toCString(item, scope).address();
            return (int) clientWriteBool.invokeExact(client, cdomain, citem, value);
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    /* 读 MMS 浮点叶子。 */
    static float clientReadFloat(MemoryAddress client, String domain, String item) {
        try (ResourceScope scope = ResourceScope.newConfinedScope()) {
            MemoryAddress cdomain = CLinker.toCString(domain, scope).address();
            MemoryAddress citem = CLinker.toCString(item, scope).address();
            MemorySegment box = MemorySegment.allocateNative(4, scope);
            check((int) clientReadFloat.invokeExact(client, cdomain, citem, box.address()));
            return MemoryAccess.getFloat(box);
        } catch (IecException e) {
            throw e;
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    /* 写 MMS 浮点叶子。 */
    static int clientWriteFloat(MemoryAddress client, String domain, String item, float value) {
        try (ResourceScope scope = ResourceScope.newConfinedScope()) {
            MemoryAddress cdomain = CLinker.toCString(domain, scope).address();
            MemoryAddress citem = CLinker.toCString(item, scope).address();
            return (int) clientWriteFloat.invokeExact(client, cdomain, citem, value);
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    /* 读 MMS FLOAT64 叶子；32 位浮点会提升成 double。 */
    static double clientReadDouble(MemoryAddress client, String domain, String item) {
        try (ResourceScope scope = ResourceScope.newConfinedScope()) {
            MemoryAddress cdomain = CLinker.toCString(domain, scope).address();
            MemoryAddress citem = CLinker.toCString(item, scope).address();
            MemorySegment box = MemorySegment.allocateNative(8, scope);
            check((int) clientReadDouble.invokeExact(client, cdomain, citem, box.address()));
            return MemoryAccess.getDouble(box);
        } catch (IecException e) {
            throw e;
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    /* 写 MMS FLOAT64 叶子。 */
    static int clientWriteDouble(MemoryAddress client, String domain, String item, double value) {
        try (ResourceScope scope = ResourceScope.newConfinedScope()) {
            MemoryAddress cdomain = CLinker.toCString(domain, scope).address();
            MemoryAddress citem = CLinker.toCString(item, scope).address();
            return (int) clientWriteDouble.invokeExact(client, cdomain, citem, value);
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    /* 把认证口令写入关联请求。 */
    static int clientSetPassword(MemoryAddress client, String password) {
        try (ResourceScope scope = ResourceScope.newConfinedScope()) {
            MemoryAddress cp = password == null ? MemoryAddress.NULL : CLinker.toCString(password, scope).address();
            return (int) clientSetPassword.invokeExact(client, cp);
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    /* 8-1 OSI 选择子。 */
    static int clientSetOsi(MemoryAddress client, String tsel, String ssel, String psel, String apTitle, int aeQual) {
        try (ResourceScope scope = ResourceScope.newConfinedScope()) {
            return (int) clientSetOsi.invokeExact(client,
                    tsel == null ? MemoryAddress.NULL : CLinker.toCString(tsel, scope).address(),
                    ssel == null ? MemoryAddress.NULL : CLinker.toCString(ssel, scope).address(),
                    psel == null ? MemoryAddress.NULL : CLinker.toCString(psel, scope).address(),
                    apTitle == null ? MemoryAddress.NULL : CLinker.toCString(apTitle, scope).address(),
                    aeQual);
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    /* 对端装置的 61850 版本档。 */
    static int clientSetEdition(MemoryAddress client, int edition) {
        try {
            return (int) clientSetEdition.invokeExact(client, edition);
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    /* 主站按短名指定对端档。 */
    static int clientSetEditionName(MemoryAddress client, String name) {
        try (ResourceScope scope = ResourceScope.newConfinedScope()) {
            MemoryAddress cn = name == null ? MemoryAddress.NULL : CLinker.toCString(name, scope).address();
            return (int) clientSetEditionName.invokeExact(client, cn);
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    /* 当前客户端会话的通讯档数值。 */
    static int clientEdition(MemoryAddress client) {
        try {
            return (int) clientEdition.invokeExact(client);
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    /* 当前客户端会话的通讯档短名。 */
    static String clientEditionName(MemoryAddress client) {
        try {
            return text((MemoryAddress) clientEditionName.invokeExact(client));
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    /* 客户端证书。随后 connectTls 送给对端。 */
    static int clientSetTls(MemoryAddress client, String certFile, String keyFile) {
        try (ResourceScope scope = ResourceScope.newConfinedScope()) {
            return (int) clientSetTls.invokeExact(client,
                    certFile == null ? MemoryAddress.NULL : CLinker.toCString(certFile, scope).address(),
                    keyFile == null ? MemoryAddress.NULL : CLinker.toCString(keyFile, scope).address());
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    /* 先 TLS 再 COTP/MMS。 */
    static int clientConnectTls(MemoryAddress client, String host, short port, int timeoutMs, String caFile) {
        try (ResourceScope scope = ResourceScope.newConfinedScope()) {
            return (int) clientConnectTls.invokeExact(client,
                    CLinker.toCString(host, scope).address(), port, timeoutMs,
                    caFile == null ? MemoryAddress.NULL : CLinker.toCString(caFile, scope).address());
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    /* 读 MMS 有符号整数叶子。 */
    static int clientReadInt(MemoryAddress client, String domain, String item) {
        try (ResourceScope scope = ResourceScope.newConfinedScope()) {
            MemorySegment box = MemorySegment.allocateNative(4, scope);
            check((int) clientReadInt.invokeExact(client, CLinker.toCString(domain, scope).address(),
                    CLinker.toCString(item, scope).address(), box.address()));
            return MemoryAccess.getInt(box);
        } catch (IecException e) {
            throw e;
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    /* 写 MMS 有符号整数叶子。 */
    static int clientWriteInt(MemoryAddress client, String domain, String item, int value) {
        try (ResourceScope scope = ResourceScope.newConfinedScope()) {
            return (int) clientWriteInt.invokeExact(client, CLinker.toCString(domain, scope).address(),
                    CLinker.toCString(item, scope).address(), value);
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    /* 读 MMS 无符号整数叶子。 */
    static int clientReadUint(MemoryAddress client, String domain, String item) {
        try (ResourceScope scope = ResourceScope.newConfinedScope()) {
            MemorySegment box = MemorySegment.allocateNative(4, scope);
            check((int) clientReadUint.invokeExact(client, CLinker.toCString(domain, scope).address(),
                    CLinker.toCString(item, scope).address(), box.address()));
            return MemoryAccess.getInt(box);
        } catch (IecException e) {
            throw e;
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    /* 写 MMS 无符号整数叶子。 */
    static int clientWriteUint(MemoryAddress client, String domain, String item, int value) {
        try (ResourceScope scope = ResourceScope.newConfinedScope()) {
            return (int) clientWriteUint.invokeExact(client, CLinker.toCString(domain, scope).address(),
                    CLinker.toCString(item, scope).address(), value);
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    /* 读可见字符串 MMS 对象。 */
    static String clientReadVis(MemoryAddress client, String domain, String item) {
        try (ResourceScope scope = ResourceScope.newConfinedScope()) {
            MemorySegment buf = MemorySegment.allocateNative(256, scope);
            check((int) clientReadVis.invokeExact(client, CLinker.toCString(domain, scope).address(),
                    CLinker.toCString(item, scope).address(), buf.address(), 256L));
            return CLinker.toJavaString(buf.address());
        } catch (IecException e) {
            throw e;
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    /* 写可见字符串 MMS 对象。 */
    static int clientWriteVis(MemoryAddress client, String domain, String item, String text) {
        try (ResourceScope scope = ResourceScope.newConfinedScope()) {
            return (int) clientWriteVis.invokeExact(client, CLinker.toCString(domain, scope).address(),
                    CLinker.toCString(item, scope).address(), CLinker.toCString(text, scope).address());
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    /* 记下可见字符串上限。cap 为 0 清掉。 */
    static int clientSetVisCap(MemoryAddress client, String domain, String item, int cap) {
        try (ResourceScope scope = ResourceScope.newConfinedScope()) {
            return (int) clientSetVisCap.invokeExact(client, CLinker.toCString(domain, scope).address(),
                    CLinker.toCString(item, scope).address(), cap);
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    /* 已记下的可见字符串上限。没有则返回 0。 */
    static int clientVisCap(MemoryAddress client, String domain, String item) {
        try (ResourceScope scope = ResourceScope.newConfinedScope()) {
            return (int) clientVisCap.invokeExact(client, CLinker.toCString(domain, scope).address(),
                    CLinker.toCString(item, scope).address());
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    /* 读 Unicode255 MMS 对象。 */
    static String clientReadUtf8(MemoryAddress client, String domain, String item) {
        try (ResourceScope scope = ResourceScope.newConfinedScope()) {
            MemorySegment buf = MemorySegment.allocateNative(256, scope);
            check((int) clientReadUtf8.invokeExact(client, CLinker.toCString(domain, scope).address(),
                    CLinker.toCString(item, scope).address(), buf.address(), 256L));
            return CLinker.toJavaString(buf.address());
        } catch (IecException e) {
            throw e;
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    /* 写 Unicode255 MMS 对象。 */
    static int clientWriteUtf8(MemoryAddress client, String domain, String item, String text) {
        try (ResourceScope scope = ResourceScope.newConfinedScope()) {
            return (int) clientWriteUtf8.invokeExact(client, CLinker.toCString(domain, scope).address(),
                    CLinker.toCString(item, scope).address(), CLinker.toCString(text, scope).address());
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    /* Select：读 SBO。 */
    static String clientSelect(MemoryAddress client, String domain, String item) {
        try (ResourceScope scope = ResourceScope.newConfinedScope()) {
            MemorySegment buf = MemorySegment.allocateNative(160, scope);
            check((int) clientSelect.invokeExact(client, CLinker.toCString(domain, scope).address(),
                    CLinker.toCString(item, scope).address(), buf.address(), 160L));
            return CLinker.toJavaString(buf.address());
        } catch (IecException e) {
            throw e;
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    /* SelectWithValue：写 SBOw。 */
    static int clientSelectWithValue(MemoryAddress client, String domain, String item, int ctlVal, int ctlNum, int test, int check) {
        try (ResourceScope scope = ResourceScope.newConfinedScope()) {
            return (int) clientSelectWithValue.invokeExact(client, CLinker.toCString(domain, scope).address(),
                    CLinker.toCString(item, scope).address(), ctlVal, ctlNum, test, check);
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    /* Operate：写 Oper。 */
    static int clientOperate(MemoryAddress client, String domain, String item, int ctlVal, int ctlNum, int test, int check) {
        try (ResourceScope scope = ResourceScope.newConfinedScope()) {
            return (int) clientOperate.invokeExact(client, CLinker.toCString(domain, scope).address(),
                    CLinker.toCString(item, scope).address(), ctlVal, ctlNum, test, check);
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    /* Cancel：写 Cancel。 */
    static int clientControlCancel(MemoryAddress client, String domain, String item, int ctlVal, int ctlNum, int test, int check) {
        try (ResourceScope scope = ResourceScope.newConfinedScope()) {
            return (int) clientControlCancel.invokeExact(client, CLinker.toCString(domain, scope).address(),
                    CLinker.toCString(item, scope).address(), ctlVal, ctlNum, test, check);
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    /* 取服务器里的逻辑设备目录。 */
    static String clientServerDir(MemoryAddress client) {
        try (ResourceScope scope = ResourceScope.newConfinedScope()) {
            MemorySegment buf = MemorySegment.allocateNative(4096, scope);
            check((int) clientServerDir.invokeExact(client, buf.address(), 4096L));
            return CLinker.toJavaString(buf.address());
        } catch (IecException e) {
            throw e;
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    /* 列出命名变量。 */
    static String clientNames(MemoryAddress client, String domain) {
        try (ResourceScope scope = ResourceScope.newConfinedScope()) {
            MemorySegment buf = MemorySegment.allocateNative(4096, scope);
            MemoryAddress cd = domain == null ? MemoryAddress.NULL : CLinker.toCString(domain, scope).address();
            check((int) clientNames.invokeExact(client, cd, buf.address(), 4096L));
            return CLinker.toJavaString(buf.address());
        } catch (IecException e) {
            throw e;
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    /* MMS Identify。 */
    static String clientIdentify(MemoryAddress client) {
        try (ResourceScope scope = ResourceScope.newConfinedScope()) {
            MemorySegment vendor = MemorySegment.allocateNative(128, scope);
            MemorySegment model = MemorySegment.allocateNative(128, scope);
            MemorySegment rev = MemorySegment.allocateNative(128, scope);
            check((int) clientIdentify.invokeExact(client, vendor.address(), 128L, model.address(), 128L, rev.address(), 128L));
            return CLinker.toJavaString(vendor.address()) + "/" + CLinker.toJavaString(model.address()) + "/"
                    + CLinker.toJavaString(rev.address());
        } catch (IecException e) {
            throw e;
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    /* 读服务器状态，返回 logical。physical 写到调用方不需要时忽略。 */
    static int clientStatus(MemoryAddress client) {
        try (ResourceScope scope = ResourceScope.newConfinedScope()) {
            MemorySegment logical = MemorySegment.allocateNative(4, scope);
            MemorySegment physical = MemorySegment.allocateNative(4, scope);
            check((int) clientStatus.invokeExact(client, logical.address(), physical.address()));
            return MemoryAccess.getInt(logical);
        } catch (IecException e) {
            throw e;
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    /* GetDataDefinition 种类短名。 */
    static String clientDataDef(MemoryAddress client, String domain, String item) {
        try (ResourceScope scope = ResourceScope.newConfinedScope()) {
            MemorySegment buf = MemorySegment.allocateNative(256, scope);
            check((int) clientDataDef.invokeExact(client, CLinker.toCString(domain, scope).address(),
                    CLinker.toCString(item, scope).address(), buf.address(), 256L));
            return CLinker.toJavaString(buf.address());
        } catch (IecException e) {
            throw e;
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    /* 客户端作为文件服务时的 FileRead 块长。n 为 0 恢复 4096。 */
    static int clientSetFileChunk(MemoryAddress client, long n) {
        try {
            return (int) clientSetFileChunk.invokeExact(client, n);
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    /* 读客户端作为文件服务时的 FileRead 块长。 */
    static long clientFileChunk(MemoryAddress client) {
        try {
            return (long) clientFileChunk.invokeExact(client);
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    /* 文件目录。 */
    static String clientFileDir(MemoryAddress client) {
        try (ResourceScope scope = ResourceScope.newConfinedScope()) {
            MemorySegment buf = MemorySegment.allocateNative(4096, scope);
            check((int) clientFileDir.invokeExact(client, buf.address(), 4096L));
            return CLinker.toJavaString(buf.address());
        } catch (IecException e) {
            throw e;
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    /* GetFile：连续打开、读、关闭。 */
    static byte[] clientFileGet(MemoryAddress client, String name, int cap) {
        try (ResourceScope scope = ResourceScope.newConfinedScope()) {
            MemorySegment dst = MemorySegment.allocateNative(cap, scope);
            MemorySegment outLen = MemorySegment.allocateNative(8, scope);
            check((int) clientFileGet.invokeExact(client, CLinker.toCString(name, scope).address(), dst.address(),
                    (long) cap, outLen.address()));
            int n = (int) MemoryAccess.getLongAtOffset(outLen, 0);
            byte[] data = new byte[n];
            for (int i = 0; i < n; i++) {
                data[i] = MemoryAccess.getByteAtOffset(dst, i);
            }
            return data;
        } catch (IecException e) {
            throw e;
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    /* 打开或关闭报告/GOOSE/SV/日志控制块。 */
    static int clientCbEnable(MemoryAddress client, String domain, String item, int enabled) {
        try (ResourceScope scope = ResourceScope.newConfinedScope()) {
            return (int) clientCbEnable.invokeExact(client, CLinker.toCString(domain, scope).address(),
                    CLinker.toCString(item, scope).address(), enabled);
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    /* 触发一次总召。 */
    static int clientReportGi(MemoryAddress client, String domain, String item) {
        try (ResourceScope scope = ResourceScope.newConfinedScope()) {
            return (int) clientReportGi.invokeExact(client, CLinker.toCString(domain, scope).address(),
                    CLinker.toCString(item, scope).address());
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    /* 当前已关联连接数。 */
    static int serverConnCount(MemoryAddress server) {
        try {
            return (int) serverConnCount.invokeExact(server);
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    /* 最大连接数。 */
    static int serverSetMaxConn(MemoryAddress server, int n) {
        try {
            return (int) serverSetMaxConn.invokeExact(server, n);
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    /* 关联口令。 */
    static int serverSetPassword(MemoryAddress server, String password) {
        try (ResourceScope scope = ResourceScope.newConfinedScope()) {
            MemoryAddress cp = password == null ? MemoryAddress.NULL : CLinker.toCString(password, scope).address();
            return (int) serverSetPassword.invokeExact(server, cp);
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    /* 8-1 OSI 选择子。 */
    static int serverSetOsi(MemoryAddress server, String tsel, String ssel, String psel, String apTitle, int aeQual) {
        try (ResourceScope scope = ResourceScope.newConfinedScope()) {
            return (int) serverSetOsi.invokeExact(server,
                    tsel == null ? MemoryAddress.NULL : CLinker.toCString(tsel, scope).address(),
                    ssel == null ? MemoryAddress.NULL : CLinker.toCString(ssel, scope).address(),
                    psel == null ? MemoryAddress.NULL : CLinker.toCString(psel, scope).address(),
                    apTitle == null ? MemoryAddress.NULL : CLinker.toCString(apTitle, scope).address(),
                    aeQual);
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    /* 服务端 TLS 证书。 */
    static int serverSetTls(MemoryAddress server, String certFile, String keyFile) {
        try (ResourceScope scope = ResourceScope.newConfinedScope()) {
            return (int) serverSetTls.invokeExact(server,
                    certFile == null ? MemoryAddress.NULL : CLinker.toCString(certFile, scope).address(),
                    keyFile == null ? MemoryAddress.NULL : CLinker.toCString(keyFile, scope).address());
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    /* TLS 信任锚。 */
    static int serverSetTlsCa(MemoryAddress server, String caFile) {
        try (ResourceScope scope = ResourceScope.newConfinedScope()) {
            MemoryAddress ca = caFile == null ? MemoryAddress.NULL : CLinker.toCString(caFile, scope).address();
            return (int) serverSetTlsCa.invokeExact(server, ca);
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    /* IEC 62351-4 服务端 ACSE 证书。 */
    static int serverSetAcseCert(MemoryAddress server, String certFile, String keyFile, String caFile) {
        try (ResourceScope scope = ResourceScope.newConfinedScope()) {
            return (int) serverSetAcseCert.invokeExact(server,
                    certFile == null ? MemoryAddress.NULL : CLinker.toCString(certFile, scope).address(),
                    keyFile == null ? MemoryAddress.NULL : CLinker.toCString(keyFile, scope).address(),
                    caFile == null ? MemoryAddress.NULL : CLinker.toCString(caFile, scope).address());
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    /* 写有符号整数叶子。 */
    static int nodeSetInt(MemoryAddress node, int value) {
        try {
            return (int) nodeSetInt.invokeExact(node, value);
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    /* 读有符号整数叶子。 */
    static int nodeGetInt(MemoryAddress node) {
        try (ResourceScope scope = ResourceScope.newConfinedScope()) {
            MemorySegment box = MemorySegment.allocateNative(4, scope);
            check((int) nodeGetInt.invokeExact(node, box.address()));
            return MemoryAccess.getInt(box);
        } catch (IecException e) {
            throw e;
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    /* 写无符号整数叶子。 */
    static int nodeSetUint(MemoryAddress node, int value) {
        try {
            return (int) nodeSetUint.invokeExact(node, value);
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    /* 读无符号整数叶子。 */
    static int nodeGetUint(MemoryAddress node) {
        try (ResourceScope scope = ResourceScope.newConfinedScope()) {
            MemorySegment box = MemorySegment.allocateNative(4, scope);
            check((int) nodeGetUint.invokeExact(node, box.address()));
            return MemoryAccess.getInt(box);
        } catch (IecException e) {
            throw e;
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    /* 写可见字符串叶子。 */
    static int nodeSetVis(MemoryAddress node, String text) {
        try (ResourceScope scope = ResourceScope.newConfinedScope()) {
            return (int) nodeSetVis.invokeExact(node, CLinker.toCString(text, scope).address());
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    /* 读可见字符串叶子。 */
    static String nodeVis(MemoryAddress node) {
        try {
            return text((MemoryAddress) nodeVis.invokeExact(node));
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    /* 写 Unicode255 叶子。 */
    static int setUtf8(MemoryAddress node, String text) {
        try (ResourceScope scope = ResourceScope.newConfinedScope()) {
            return (int) setUtf8.invokeExact(node, CLinker.toCString(text, scope).address());
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    /* 读 Unicode255 叶子。 */
    static String getUtf8(MemoryAddress node) {
        try (ResourceScope scope = ResourceScope.newConfinedScope()) {
            MemorySegment buf = MemorySegment.allocateNative(256, scope);
            check((int) getUtf8.invokeExact(node, buf.address(), 256L));
            return CLinker.toJavaString(buf.address());
        } catch (IecException e) {
            throw e;
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    /* 取代布尔过程值。 */
    static int nodeSubstituteBool(MemoryAddress node, int enabled, int value, short quality) {
        try {
            return (int) nodeSubstituteBool.invokeExact(node, enabled, value, quality);
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }
}

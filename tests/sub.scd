<?xml version="1.0" encoding="UTF-8"?>
<SCL xmlns="http://www.iec.ch/61850/2003/SCL" version="2007" revision="B" release="4">
  <Header id="SUBSCD" version="1" revision="A" toolID="iec61850"/>
  <IED name="PUB" manufacturer="iec61850" type="libiec61850" configVersion="1">
    <AccessPoint name="S1">
      <Server>
        <Authentication none="true"/>
        <LDevice inst="LD0">
          <LN0 lnClass="LLN0" inst="" lnType="LLN0_T">
            <DataSet name="dsMeas">
              <FCDA ldInst="LD0" prefix="" lnClass="GGIO" lnInst="1" doName="Ind1" daName="stVal" fc="ST"/>
              <FCDA ldInst="LD0" prefix="" lnClass="GGIO" lnInst="1" doName="AnIn1" daName="mag.f" fc="MX"/>
            </DataSet>
            <GSEControl name="gcb" datSet="dsMeas" confRev="1" appID="PUB/LLN0.gcb"/>
            <SampledValueControl name="svcb" datSet="dsMeas" smvID="PUB/LLN0.svcb" smpRate="80" nofASDU="1" confRev="1">
              <SmvOpts refreshTime="true" sampleRate="true" dataSet="true" sampleMode="true"/>
            </SampledValueControl>
          </LN0>
          <LN lnClass="GGIO" inst="1" prefix="" lnType="GGIO_T"/>
        </LDevice>
      </Server>
    </AccessPoint>
  </IED>
  <IED name="SUB" manufacturer="iec61850" type="libiec61850" configVersion="1">
    <AccessPoint name="S1">
      <Server>
        <Authentication none="true"/>
        <LDevice inst="LD0">
          <LN0 lnClass="LLN0" inst="" lnType="LLN0_T"/>
          <LN lnClass="GGIO" inst="1" prefix="" lnType="GGIO_T">
            <Inputs>
              <ExtRef iedName="PUB" ldInst="LD0" prefix="" lnClass="GGIO" lnInst="1" doName="Ind1" daName="stVal"
                      intAddr="SUBLD0/GGIO1.Ind2.stVal" serviceType="GOOSE" srcCBName="gcb"/>
              <ExtRef iedName="PUB" ldInst="LD0" prefix="" lnClass="GGIO" lnInst="1" doName="AnIn1" daName="mag.f"
                      intAddr="SUBLD0/GGIO1.AnIn2.mag.f" serviceType="SMV" srcCBName="svcb"/>
            </Inputs>
          </LN>
          <LN lnClass="LGOS" inst="1" prefix="" lnType="LGOS_T"/>
          <LN lnClass="LSVS" inst="1" prefix="" lnType="LSVS_T"/>
        </LDevice>
      </Server>
    </AccessPoint>
  </IED>
  <DataTypeTemplates>
    <LNodeType id="LLN0_T" lnClass="LLN0">
      <DO name="Mod" type="INC_T"/>
      <DO name="Beh" type="INS_T"/>
      <DO name="Health" type="INS_T"/>
    </LNodeType>
    <LNodeType id="GGIO_T" lnClass="GGIO">
      <DO name="Ind1" type="SPS_T"/>
      <DO name="Ind2" type="SPS_T"/>
      <DO name="AnIn1" type="MV_T"/>
      <DO name="AnIn2" type="MV_T"/>
    </LNodeType>
    <LNodeType id="LGOS_T" lnClass="LGOS">
      <DO name="GoCBRef" type="ORG_T"/>
      <DO name="St" type="SPS_T"/>
      <DO name="SimSt" type="SPS_T"/>
      <DO name="LastStNum" type="INS_T"/>
      <DO name="ConfRevNum" type="INS_T"/>
    </LNodeType>
    <LNodeType id="LSVS_T" lnClass="LSVS">
      <DO name="SvCBRef" type="ORG_T"/>
      <DO name="St" type="SPS_T"/>
      <DO name="SimSt" type="SPS_T"/>
      <DO name="ConfRevNum" type="INS_T"/>
    </LNodeType>
    <DOType id="SPS_T" cdc="SPS">
      <DA name="stVal" fc="ST" bType="BOOLEAN"/>
      <DA name="q" fc="ST" bType="Quality"/>
      <DA name="t" fc="ST" bType="Timestamp"/>
    </DOType>
    <DOType id="MV_T" cdc="MV">
      <DA name="mag" fc="MX" bType="Struct" type="AnalogueValue"/>
      <DA name="q" fc="MX" bType="Quality"/>
      <DA name="t" fc="MX" bType="Timestamp"/>
    </DOType>
    <DAType id="AnalogueValue">
      <BDA name="f" bType="FLOAT32"/>
    </DAType>
    <DOType id="INC_T" cdc="INC">
      <DA name="stVal" fc="ST" bType="INT32"/>
      <DA name="q" fc="ST" bType="Quality"/>
      <DA name="t" fc="ST" bType="Timestamp"/>
    </DOType>
    <DOType id="INS_T" cdc="INS">
      <DA name="stVal" fc="ST" bType="INT32"/>
      <DA name="q" fc="ST" bType="Quality"/>
      <DA name="t" fc="ST" bType="Timestamp"/>
    </DOType>
    <DOType id="ORG_T" cdc="ORG">
      <DA name="setSrcRef" fc="SP" bType="VisString129"/>
    </DOType>
  </DataTypeTemplates>
  <Communication>
    <SubNetwork name="StationBus">
      <ConnectedAP iedName="PUB" apName="S1">
        <Address>
          <P type="OSI-TSEL">0001</P>
          <P type="OSI-SSEL">0001</P>
          <P type="OSI-PSEL">00000001</P>
          <P type="OSI-AP-Title">1,3,9999,23</P>
          <P type="OSI-AE-Qualifier">12</P>
          <P type="IP">192.168.1.20</P>
        </Address>
        <GSE ldInst="LD0" cbName="gcb">
          <Address>
            <P type="MAC-Address">01-0C-CD-01-00-20</P>
            <P type="APPID">1002</P>
            <P type="VLAN-ID">001</P>
            <P type="VLAN-PRIORITY">4</P>
          </Address>
        </GSE>
        <SMV ldInst="LD0" cbName="svcb">
          <Address>
            <P type="MAC-Address">01-0C-CD-04-00-20</P>
            <P type="APPID">4002</P>
            <P type="VLAN-ID">001</P>
            <P type="VLAN-PRIORITY">4</P>
          </Address>
        </SMV>
      </ConnectedAP>
      <ConnectedAP iedName="SUB" apName="S1">
        <Address>
          <P type="OSI-TSEL">0001</P>
          <P type="OSI-SSEL">0001</P>
          <P type="OSI-PSEL">00000001</P>
          <P type="OSI-AP-Title">1,3,9999,23</P>
          <P type="OSI-AE-Qualifier">12</P>
          <P type="IP">192.168.1.21</P>
        </Address>
      </ConnectedAP>
    </SubNetwork>
  </Communication>
</SCL>

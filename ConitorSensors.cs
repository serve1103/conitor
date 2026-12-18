using System;
using System.IO.MemoryMappedFiles;
using System.Threading;
using System.Runtime.InteropServices;
using LibreHardwareMonitor.Hardware;

class ConitorSensors {
    [DllImport("user32.dll", CharSet=CharSet.Unicode)]
    static extern IntPtr FindWindow(string cls,string title);
    [DllImport("kernel32.dll")] static extern ulong GetTickCount64();
    static int package,core,fan,fanCount;
    static void Poll(IHardware h){
        h.Update();
        foreach(ISensor s in h.Sensors){
            if(s.SensorType==SensorType.Fan) fanCount++;
            float? value=s.Value;
            if(!value.HasValue || !(value.Value>0)) continue;
            int n=(int)Math.Round(value.Value);
            if(h.HardwareType==HardwareType.Cpu && s.SensorType==SensorType.Temperature && n<150){
                if(s.Name=="CPU Package") package=n;
                if(s.Name=="Core Max" || (s.Name.Contains("Core #") && !s.Name.Contains("Distance"))) core=Math.Max(core,n);
            }
            if(s.SensorType==SensorType.Fan && s.Name.IndexOf("CPU",StringComparison.OrdinalIgnoreCase)>=0 && n<30000) fan=n;
        }
        foreach(IHardware child in h.SubHardware) Poll(child);
    }
    static int Main(){
        try {
            using(var map=MemoryMappedFile.CreateNew(@"Local\HanWidgetSensorsV1",32))
            using(var view=map.CreateViewAccessor()){
                var pc=new Computer { IsCpuEnabled=true, IsMotherboardEnabled=true };
                pc.Open();
                try {
                    int missing=0;
                    while(missing<8){
                        missing=FindWindow("HanNativeWidget",null)==IntPtr.Zero ? missing+1 : 0;
                        package=core=fan=-1;fanCount=0;
                        foreach(IHardware h in pc.Hardware) Poll(h);
                        view.Write(0,0UL);
                        view.Write(8,package);view.Write(12,core);view.Write(16,fan);view.Write(20,fanCount);
                        Thread.MemoryBarrier();view.Write(0,GetTickCount64());
                        Thread.Sleep(2000);
                    }
                } finally { pc.Close(); }
            }
            return 0;
        } catch(Exception e){return e.HResult;}
    }
}

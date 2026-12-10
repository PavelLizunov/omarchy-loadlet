import QtQuick
import ActivityHost.Commons as Host
import "plugin" as Plugin
import "plugin/Model.js" as Model
import "mock-data.js" as MockData
import "MarketplaceCapture.js" as Capture

Window {
  id: window
  readonly property string page: Capture.page
  readonly property bool compact: page === "overview"
  width: compact ? 480 : 900
  height: compact ? 390 : 650
  visible: true
  color: Host.Color.background

  function find(item, predicate) {
    if (predicate(item)) return item
    for (var child of item.children || []) {
      var match = find(child, predicate)
      if (match) return match
    }
    return null
  }
  function populateProcesses(ctrl) {
    var dGpu = "0000:01:00.0", iGpu = "0000:06:00.0"
    ctrl._gpus = [
      { id:dGpu, vendor:"NVIDIA", name:"NVIDIA GeForce RTX 5060 Ti", usage:42, temperature:57,
        memoryUsed:4261412864, memoryTotal:17179869184, memoryKind:"vram", frequencyMHz:2200 },
      { id:iGpu, vendor:"AMD", name:"Radeon 610M", usage:12, temperature:45,
        memoryUsed:234881024, memoryTotal:2147483648, memoryKind:"shared", frequencyMHz:400 }
    ]
    var rates = [2840000, 465000, 125000, 14000, 6000]
    if (page === "processes") {
      var parent = ctrl._processes[0]
      var names = ["Firefox", "Socket", "Content", "GPU", "Extensions"]
      var other = ctrl._processes[1]
      ctrl._processes = names.map(function(name, index) {
        var rss = [1096,142,532,238,72][index]*1048576
        return Object.assign({}, parent, {name:name, app:"firefox", pid:parent.pid+index,
          cpu:[32.4,7.6,15.2,8.4,1.2][index], cpuMeasured:true,
          rss:rss, memory:rss/ctrl._snapshot.memory.total*100, elapsed:6500-index*420})
      }).concat([other])
    }
    var gpus = {}, frame = ["schema\tactivity-process-network\t1", "status\tready"]
    ctrl._processes.slice(0, rates.length).forEach(function(row, index) {
      var rx = rates[index], tx = Math.round(rx / 8)
      var gpu = [16,0,8,13,0][index], integrated = [2,0,3,7,0][index]
      gpus[row.pid+":"+row.startTicks] = {usage:Math.max(gpu,integrated),byGpu:{[dGpu]:gpu,[iGpu]:integrated}}
      frame.push(["process-network",row.pid,row.startTicks,rx,tx,rx*515,tx*443].join("\t"))
    })
    ctrl.processGpus = gpus
    ctrl.networkSample = Model.parseProcessNetwork(frame.join("\n"))
    ctrl.networkUpdatedAt = Date.now()
    ctrl.processGpusUpdatedAt = ctrl.networkUpdatedAt
    ctrl.freshnessClock = ctrl.networkUpdatedAt
  }
  function populateMemory(watch) {
    watch.notificationsEnabled = false
    watch.begin()
    var end = 1796832000
    for (var index = 0; index <= 36; ++index) {
      var elapsed = index*30, anon = 540000+index*24576+Math.round(Math.sin(index/3)*28000)
      var frame = ["schema\tactivity-memory-watch\t1", ["sample",end-1080+elapsed,100+elapsed,100+elapsed,"demo"].join("\t")]
      var system = {MemTotal:33554432,MemAvailable:21220000-index*67000+Math.round(Math.sin(index/4)*600000),Cached:4200000,
        SReclaimable:240000,AnonPages:7400000+index*22700,Shmem:200000,SUnreclaim:300000,SwapTotal:8000000,SwapFree:7600000}
      for (var field of Object.keys(system)) frame.push(["memory",field,system[field]].join("\t"))
      frame.push("pressure\tsome\t0.00", "pressure\tfull\t0.00",
        ["process",41820,1000,1,"S",anon+160000,anon,0,anon+82000,anon+13300,"Firefox"].join("\t"),
        "coverage\t1\t1\t1\t0\t0\t0\t3")
      watch.observe(frame.join("\n"))
    }
    watch.stop()
    watch.clock = end
  }

  Plugin.Panel {
    id: plugin
    anchors.fill: parent
    settings: ({locale:"en", iconMotion:false, iconIndicator:false, compactTile1:"gpu", activePowerProfile:"games",
      fanPlace_pwm2:"fan_cpu", fanPlace_pwm3:"fan_front"})
    Component.onCompleted: {
      Host.Style.fontBaseSize = 12
      plugin.open()
      plugin.setExpanded(!window.compact)
      plugin.showPage(window.page === "cooling" ? "sensors" : window.page === "processes" ? "overview" : window.page)
      Qt.callLater(function() {
        var ctrl = plugin.activityController
        ctrl.stop(); MockData.populate(ctrl)
        window.populateProcesses(ctrl)
        ctrl.updateGlance(ctrl._snapshot)
        ctrl.updateThermal(ctrl._thermalSnapshot)
        var profiles = window.find(plugin, function(item) { return item.objectName === "powerProfiles" })
        profiles.cpuCapabilities = {boost:"1", platformProfile:"performance", platformProfileChoices:["quiet","balanced","performance"],
          policies:[{scaling_governor:"performance", scaling_available_governors:"powersave performance",
            energy_performance_preference:"performance", energy_performance_available_preferences:"performance balance_performance power",
            scaling_max_freq:"4800000", cpuinfo_min_freq:"400000", cpuinfo_max_freq:"5400000"}]}
        profiles.capabilitiesReady = true
        if (window.page === "processes") {
          plugin.searchField.text = "firefox"
          plugin.setSort("network")
        } else if (window.page === "profiles") {
          profiles.selectProfile("games")
          profiles.beginEdit()
          profiles.changeCpu("platformProfile", "performance")
          profiles.changeCpu("maxMHz", 4800)
          profiles.changeFan("pwm2", "65", false)
        } else if (window.page === "memory") {
          window.populateMemory(window.find(plugin, function(item) { return item.objectName === "memoryWatch" }))
        } else if (window.page === "cooling") {
          var data = ctrl._sensorSnapshot
          ctrl._sensorSnapshot = Object.assign({},data,{temperatures:data.temperatures.concat([
            {id:"memory-temp",label:"DIMMs",category:"memory",value:41},
            {id:"storage-temp",label:"NVMe",category:"storage",value:36}
          ]),fans:data.fans.concat([
            {id:"fan3",label:"fan3",category:"motherboard",unit:"rpm",value:1125},
            {id:"gpu-fan",category:"gpu",unit:"percent",value:36}
          ])})
          plugin.computerMapVisible = true
        }
        capture.start()
      })
    }
  }

  Timer {
    id: capture
    interval: 250
    onTriggered: {
      if (window.page === "processes" && (plugin.sortedProcesses.length !== 5 || plugin.processTotals.measured !== 5)
          || window.page === "cooling" && !plugin.sensorsOpen) {
        Qt.exit(1)
        return
      }
      Host.Color.background="#1a1b26"; Host.Color.foreground="#c0caf5"
      Host.Color.accent="#7aa2f7"; Host.Color.urgent="#f7768e"; Host.Color.warning="#e0af68"
      var panel = window.find(plugin, function(item) { return item.fittedContentWidth !== undefined })
      if (!panel || !panel.grabToImage(function(result) {
        Qt.exit(result.saveToFile(Capture.output) ? 0 : 1)
      })) Qt.exit(1)
    }
  }
}

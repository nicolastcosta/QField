# Apropria API Documentation

Welcome to the Apropria API documentation page. Apropria brings the power of QGIS into the field and offers a flexible plugin framework that allows you to extend, customise, and automate your field workflows using QML and JavaScript.

---

## 🧩 Overview

Apropria offers two types of plugins:

- **Project Plugins** — Activated when a specific QGIS project is opened in Apropria.
- **App-Wide Plugins** — Loaded at application runtime and active across all projects.

The plugin system is based on Qt’s QML engine, making it fully cross-platform.

---

## ✅ Why Use Apropria Plugins

- Build **custom UI elements**, map tools, overlays, and automation.
- Implement **project-specific workflows** by bundling plugins with your `.qgs` / `.qgz` project.
- Deploy **organisation-wide extensions** through app-wide plugins.
- Automate field tasks such as:
  - taking a photo and automatically creating a feature,
  - running custom validity checks,
  - adding guided workflows to the map canvas.
- Extend Apropria without recompiling the app.

---

## 📁 Plugin Types & Deployment

### **Project Plugins**

Project plugins are placed next to the project file. The plugin must have the same filename as the project but use the `.qml` extension. Example:

- `birdwatcher.qgz`
- `birdwatcher.qml`

These project plugins are automatically discovered and included when packaging a project with QFieldSync or Apropria Cloud. They are easy to distrubte through Apropria Cloud and are ideal for project-based workflows supporting field campaigns.

### **App-Wide Plugins**

To develop an app-wide plugin, add a new folder in the Apropria's app directory's plugins subfolder. Its exact location can be discovered by opening the _About Apropria_ popup in Apropria and clicking on the Apropria app location label at the bottom of the screen.

The created plugin folder must contain a main.qml file which will be used by Apropria to activate the plugin.

An optional metadata.txt can also be used to provide basic details such as the plugin name, brief description, and author name.
A sample typical `metadata.txt` content would look like this:

```ini
[general]
name=Hello World Plugin
description=This is simple and brief description.
author=OPENGIS.ch
icon=logo.svg
```

To ship the plugin, compress the content of your plugin folder into a ZIP file. The main.qml must reside at the root of your ZIP file, while the ZIP file name itself should mirror your plugin folder name. The ZIP file name can contain a version suffix - such as 'my-plugin-v1.0.zip' - which Apropria will remove from the installed plugin folder name. The compressed ZIP file can then be installed in Apropria's plugin manager via the _Install plugin from URL_ button.

This [Apropria template plugin](https://github.com/opengisch/qfield-template-plugin) offers a simple skeleton from which you can build plugins from scratch.

---

## 🔎 What you'll find here

- **C++ Classes**
  Low-level APIs that implement Apropria's core functionality: map rendering, feature editing, project handling, position tracking, and more. Look for properties and invokable functions to know what is exposed to plugins.

- **QML Items**
  QML components used to build Apropria's user interface and tools. These are especially relevant if you are creating custom QML plugins, prototypes, or tailored builds of Apropria.

---

## 🧠 Core Interfaces

Apropria exposes an [`iface`](Apropria/classAppInterface.md) object and a set of utility modules.

### **Key `iface` functions**

- `iface.mainWindow()` – access to the main application window
- `iface.mapCanvas()` – retrieve the main [map canvas](Apropria/classMapCanvas.md) and [map settings](Apropria/classQgsQuickMapSettings.md)
- `iface.positioning()` – retrieve the [positioning](Apropria/classPositioning.md) object
- `iface.addItemToPluginsToolbar(item)` – add custom toolbar buttons overlays in the main window
- `iface.addItemToDashboardActionsToolbar(item)` – add actions to the side dashboard
- `iface.addItemToCanvasActionsToolbar(item)` – add actions to the map canvas long-press menu
- `iface.findItemByObjectName("name")` – access internal Apropria components using their objectName property

### **Utility objects**

Examples:

- `GeometryUtils.createGeometryFromWkt()`
- `FeatureUtils.createFeature()`

These allow plugins to create features, manipulate geometry, work with the camera, and more.

---

## 🛠 Getting Started

Minimal plugin example:

```qml
import QtQuick
import org.qfield

Item {
  Component.onCompleted: {
    iface.mainWindow().displayToast("Hello Apropria Plugin!")
  }
}
```

## 📘 Resources

- [Example plugins](https://github.com/topics/qfield-plugin){:target="_blank"}
- [Supercharge your fieldwork with Apropria’s project and app-wide plugins](https://www.opengis.ch/2024/06/18/supercharge-your-fieldwork-with-qfields-project-and-app-wide-plugins/){:target="_blank"}


## 🎯 Best Practices

- Use versioned ZIP filenames for app-wide plugins.
- Ensure project plugins are named exactly like the project file.
- Test plugins on desktop before deployment to mobile. PluginReloader plugin is your friend.
- Use plugins for workflow extensions, not for overriding Apropria core behaviour.

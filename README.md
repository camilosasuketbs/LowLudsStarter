# LowLudsStarter

Three Windows examples built with CA2.

| Project | What to try |
| --- | --- |
| [Ghost Run](ghost-run/) | Draw a track and race the included ghost. [Watch the demo](ghost-run/CA2-Ghost-Run.mp4) |
| [Route Lens](route-lens/) | Explore links in the sample site. [Watch the demo](route-lens/CA2-Route-Lens.mp4) |
| [Frame Inspector](frame-inspector/) | Step through the layers of a gauge to find the hidden needle. |

## Build on Windows

Use a built [Windows Simple](https://github.com/ca2/windows-simple) checkout or a compatible SDK. The suite repositories organize the source and dependencies. They do not include a prebuilt SDK.

From a project folder, pass the SDK path to build.cmd. For example, if windows-simple and windows-LowLudsStarter are side by side, run these commands in Command Prompt from this repository.

    cd frame-inspector
    build.cmd "..\..\..\..\windows-simple"

The executable goes in the project's out folder. See each project's README for controls and build options.

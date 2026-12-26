# 2027 roadmap

* [Main targets](#main-targets)
* [Development AI policy](#development-ai-policy)
* [Target-1: Integrate an AI assistant in Designer](#target-1-integrate-an-ai-assistant-in-designer)
* [Target-2: NAppGUI improvements in GTNAP/HBNAP applications](#target-2-nappgui-improvements-in-gtnaphbnap-applications)
* [Sprint planning](#sprint-planning-the-orderpriority-can-change)
* [Alternative target: GTNAP general terminal and CUALIB simplification](#alternative-target-gtnap-general-terminal-and-cualib-simplification)

During 2026, NAppGUI gained new widgets (lines, groups, tabs, trees, calendar), HiDPI support on Windows and Linux, and a Wayland backend. All of this reached Designer and HBNAP, so Harbour applications can now combine the CUALIB windows with modern forms. In 2027 we want to make those forms much faster to create and more useful for the people who work with them every day.

## Main targets

**Integrate an AI assistant in Designer.** Describe a form in plain language and refine it by talking to the assistant, inside Designer itself. Designer is already a great help compared to coding forms by hand, but it is still very mouse-intensive: like any other graphic design application, it requires performing actions one by one and editing properties with the mouse. Integrating an AI assistant will increase design productivity, without ever giving up direct manual control over the editor. Programmers will also be able to use the assistant from Visual Studio Code, creating the form and its Harbour code in the same conversation.

**NAppGUI improvements in GTNAP/HBNAP applications.** Editable tables, clipboard, file drag and drop, richer edit boxes and sharp images on modern displays. For example, in an HBNAP application the user will be able to:

- Drag a `.dbf` file onto a TableView and see its content.
- Correct a price or a phone number directly in the list, without opening another form.
- Copy several rows of a table and paste them into a spreadsheet.
- Open a calendar or a list of values from an icon inside the edit box itself.
- Increase or decrease a quantity with the up/down buttons of the field.
- See sharp icons and pictures on high-resolution displays.

There is also an **alternative target**: turning GTNAP into a general Harbour terminal and simplifying CUALIB. We have it in mind and it is already analyzed, but it is not part of the 2027 plan. It is presented [at the end of this document](#alternative-target-gtnap-general-terminal-and-cualib-simplification).

In addition, 4 sprints are reserved for maintenance and specific requests from Aspec.

| Block | Sprints |
|---|---|
| Target-1: Designer and AI assistant | 10 |
| Target-2: NAppGUI improvements in GTNAP/HBNAP applications | 10 |
| Maintenance tasks | 4 |

## Development AI policy

Since the second half of 2026, Claude Code has been part of the development of both NAppGUI and GTNAP/HBNAP. AI tools help us to be more productive with the same working time, delivering more value to the end user. They have also allowed us to be more ambitious when planning this roadmap.

- **What we use it for:** AI assistants are used to plan tasks, to write code and to test.
- **How we work with it:** all the solutions proposed by the assistant are actively reviewed, discussed and tested. We do not practice strict "vibe coding".
- **Who is responsible:** all the work is guided, supervised and directed by Fran García.

## Target-1: Integrate an AI assistant in Designer

First, Designer will be completed with the NAppGUI widget properties that it does not support yet. Then, the AI assistant will be integrated:

- A chat area below the canvas, with the conversation history.
- It understands specific orders ("Add 10px to the right margin of the customer address layout") and high-level requests ("Design a form to enter customer data, with the photo at the top").
- It can also operate Designer: open a form, save the changes, etc.
- Changes are displayed on the canvas and can be undone, like any other edit.
- Users link their own external AI account. Designer will not include any embedded account. Claude Code will be the first supported assistant, and others may be added in the future. The details of the account link depend on the provider's terms of use.
- The assistant is optional. Designer will remain fully functional without it.

![designer_ai](./images/designer_ai.png)

*Sketch of the AI assistant in Designer. The final appearance may change.*

Integration with Visual Studio Code is also planned, through a lightweight extension that will allow programmers to:

- Open a `.nfm` form in Designer from the project files.
- Connect Claude Code with Designer without manual configuration.
- Show a preview of the form next to the code, updated with each change. It is a view only: manual editing is still done in Designer.
- Work with Designer in the background, without its window on screen.

![designer_vscode](./images/designer_vscode.png)

*Sketch of the Visual Studio Code extension, with Designer in the background. The final appearance may change.*

## Target-2: NAppGUI improvements in GTNAP/HBNAP applications

Each NAppGUI improvement is planned together with its integration into Designer, HBNAP and GTNAP, so that it becomes a visible improvement in the final applications.

| Improvement | What it brings to the applications |
|---|---|
| Editable tables | Correct data directly in the list, without opening another form |
| Clipboard in tables | Copy rows and paste them into a spreadsheet |
| Edit boxes with inner icons and up/down buttons | Search, calendar or list of values inside the field itself |
| File drag and drop | Open or attach files by dropping them on the window |
| HiDPI images | Sharp icons and pictures on high-resolution displays |
| Localized images | Images that change with the application language, as texts already do |
| Drawing clipping | Cleaner drawing in custom views and in the Designer canvas |

## Sprint planning. The order/priority can change.

- Sprint 1: Complete widget properties in Designer.
- Sprint 2: AI assistant (I): Designer commands and connection with Claude Code.
- Sprint 3: AI assistant (II): Form editing commands.
- Sprint 4: AI assistant (III): Chat area in Designer.
- Sprint 5: AI assistant (IV): High-level form design (I).
- Sprint 6: --> Reserved for maintenance and Aspec requests.
- Sprint 7: AI assistant (V): High-level form design (II).
- Sprint 8: AI assistant (VI): Account information, tests and documentation. First version.
- Sprint 9: Drawing clipping and localized images.
- Sprint 10: Editable tables and clipboard (I).
- Sprint 11: Editable tables and clipboard (II).
- Sprint 12: --> Reserved for maintenance and Aspec requests.
- Sprint 13: Edit boxes with inner icons and up/down buttons.
- Sprint 14: Integration into Designer/HBNAP/GTNAP (I): Tables and edit boxes.
- Sprint 15: AI assistant (VII): Improvements based on real use.
- Sprint 16: File drag and drop.
- Sprint 17: HiDPI images (I).
- Sprint 18: --> Reserved for maintenance and Aspec requests.
- Sprint 19: HiDPI images (II).
- Sprint 20: HiDPI in GTNAP/CUALIB applications.
- Sprint 21: Integration into Designer/HBNAP/GTNAP (II): Drag and drop, images.
- Sprint 22: Visual Studio Code extension (I): Open forms, connection with Designer and preview.
- Sprint 23: Visual Studio Code extension (II): Designer in the background, installation and documentation.
- Sprint 24: --> Reserved for maintenance and Aspec requests.

## Alternative target: GTNAP general terminal and CUALIB simplification

**This target is out of the 2027 roadmap.** We present it here because it is the natural evolution of GTNAP and we want to keep it in mind for future roadmaps. It could also be brought forward if the priorities of Aspec change, replacing other tasks of the plan.

Today, GTNAP and CUALIB are closely linked. GTNAP includes rules that belong to CUALIB, and CUALIB needs separate code for text terminals and for GTNAP. This makes both of them harder to maintain and evolve. The idea is to turn GTNAP into a complete Harbour terminal, and to build a simpler CUALIB on top of it.

**What it would bring to Aspec**

- Any application or tool written in "pure" Harbour, without CUALIB, would run as a native desktop application on Windows, macOS and Linux, with no changes in its code.
- These programs could be gradually enriched with the widgets that GTNAP already offers to CUALIB: buttons, edit boxes, tables, text views and images, combined with classic text in the same window.
- CUALIB would be easier to maintain, with less and cleaner code, and the same behavior.

**How it would be done**

1. **Terminal:** native windows with text, keyboard, mouse and classic commands such as `GET` or `TBROWSE`.
2. **Widgets:** new commands to use native widgets from any Harbour program.
3. **CUALIB:** the same library on top of classic terminals and GTNAP.

Each step is useful on its own, so the work can be spread over time. Current Aspec applications are not affected by this decision: they will continue working as they do now, and GTNAP and CUALIB will still be maintained and will receive the improvements of Target-2.

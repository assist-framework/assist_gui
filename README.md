# Assist GUI

Assist GUI is the main desktop workspace for building and running ASSIST scenes. It combines the component factory, graph editor, inspectors, file actions and plugin-provided views in a single application.

## What users can do

- create and open scenes;
- place components from the factory and connect their typed pins;
- inspect data, signals and component properties;
- save the scene and its visual layout;
- load additional plugins with `-load <plugin>` when required.

The application can open a scene directly from the command line:

```console
assist_gui path/to/scene.ts
```

For most installations, use Assist Manager to select the graphical application and the scientific plugins needed by the project.

## Place in the architecture

Assist GUI is a host application rather than a scientific plugin. It relies on Assist Core for execution and persistence, GLFW for the window and event loop, ImGui for interactive tools, and the AST layer for loading and saving supported scene formats.

The graphical interface is intentionally modular: installed plugins can contribute components and dedicated views without changing the application itself.

## License

This public ASSIST module is distributed under the MIT License. ASSIST is CNRS research software developed to accelerate scientific work and collaboration.

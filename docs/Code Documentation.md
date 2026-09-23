# Code Documentation

## Windows System

* **WindowManagerSystem**: Manages all the windows within the engine.

* **WindowManager**: Base class inherited by all specific windows (About, Console, Configuration, etc.).
  * Defines the common structure and behavior for all windows.
  * Separated from the system class to isolate unique window functions and improve maintainability.

* **WindowRegistry**: Automatically registers each window.
  * Eliminates the need to manually modify the `main` file when adding new windows.
  
* **General Windows**: Represents individual windows like About or Console.
  * Every window must implement `WindowRegistry::Register` to enable automatic registration and creation.
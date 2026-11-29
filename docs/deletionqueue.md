# Deletion Queue

Vulkan objects must be destroyed in the opposite order of their creation.
A deletion queue is a list of cleanup functions that does this for me.

## The problem

Without a queue, every error path needs its own cleanup code.
The same lines are repeated, and it is easy to forget one or use the wrong order.

```mermaid
flowchart TD
    A[Init SDL] --> B[Create window]
    B --> C[Create Vulkan instance]
    C --> D[Create surface]

    B -- error --> E1["Quit SDL"]
    C -- error --> E2["Destroy window<br/>Quit SDL"]
    D -- error --> E3["Destroy instance<br/>Destroy window<br/>Quit SDL"]
```

## The solution

After each resource is created, its cleanup function is added to the queue (`push`).
At the end, `flush` runs them from the last one to the first one.

```mermaid
flowchart LR
    subgraph push["push: creation order"]
        direction LR
        P1[Quit SDL] --> P2[Destroy window] --> P3[Destroy instance] --> P4[Destroy surface]
    end
    subgraph flush["flush: reverse order"]
        direction LR
        F1[Destroy surface] --> F2[Destroy instance] --> F3[Destroy window] --> F4[Quit SDL]
    end
    push --> flush
```

## When an error happens

Only the resources that were already created are in the queue.
So `flush` never destroys something that does not exist.

```mermaid
flowchart LR
    X[Surface creation fails] --> Y[flush]
    Y --> Z1[Destroy instance] --> Z2[Destroy window] --> Z3[Quit SDL]
```

## Why I chose this approach

- Every error path is just `flush` and return.
- The order is always correct.
- It stays simple when more objects are added (device, swapchain, and more).
- It matches the approach used in vkguide.

Other options I considered: manual cleanup everywhere (too repetitive), a wrapper class for every Vulkan type (more code than I need now), and one cleanup section with `goto` (harder to read).

## Limits

This queue is for objects that live as long as the program.
Objects that are created and destroyed every frame will need their own queue later.
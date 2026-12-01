# Lodos - Vulkan Struct Guide

A short guide to every Vulkan struct we use in Lodos. The order is the order we meet them in the engine: first setup, then the frame loop. When we use a new struct for the first time, we add it here.

## 🩵 How to read a struct

A struct is a **form**. We fill it in and give it to a Vulkan function. Every form starts with `sType` (which form it is) and `pNext` (usually empty). The rest are questions. If we write `= {}`, every field starts at zero, so a field we skip keeps its default value. You only need to care about the $\color{#8E6FD8}\textsf{Key fields}$ line.

Note: `vk-bootstrap` fills some structs for us (instance, device, swapchain). They are not listed here.

## 🟣 The big picture

One frame looks like this:

```mermaid
flowchart LR
    A[Wait for fence]:::turq --> B[Acquire image]:::lav
    B --> C[Record commands]:::turq
    C --> D[Submit to GPU]:::lav
    D --> E[Present to screen]:::turq
    classDef turq fill:#17A99A,color:#ffffff,stroke:#0E7A6F
    classDef lav fill:#B7A1F0,color:#1B1230,stroke:#8E6FD8
```

The image layout changes twice during one frame:

```mermaid
flowchart LR
    U[UNDEFINED]:::lav -->|barrier 1| C[COLOR_ATTACHMENT_OPTIMAL]:::turq
    C -->|barrier 2| P[PRESENT_SRC_KHR]:::lav
    classDef turq fill:#17A99A,color:#ffffff,stroke:#0E7A6F
    classDef lav fill:#B7A1F0,color:#1B1230,stroke:#8E6FD8
```

Some structs hold other structs. An arrow means "points to":

```mermaid
flowchart TD
    subgraph Barrier
        DI[VkDependencyInfo]:::turq --> IMB[VkImageMemoryBarrier2]:::lav
        IMB --> SR[VkImageSubresourceRange]:::turq
    end
    subgraph Rendering
        RI[VkRenderingInfo]:::turq --> RAI[VkRenderingAttachmentInfo]:::lav
        RAI --> CV[VkClearValue]:::turq
    end
    subgraph Submit
        SI[VkSubmitInfo2]:::turq --> CBS[VkCommandBufferSubmitInfo]:::lav
        SI --> WS[VkSemaphoreSubmitInfo - wait]:::lav
        SI --> SS[VkSemaphoreSubmitInfo - signal]:::lav
    end
    classDef turq fill:#17A99A,color:#ffffff,stroke:#0E7A6F
    classDef lav fill:#B7A1F0,color:#1B1230,stroke:#8E6FD8
```

---

## 🟣 1. Setup (runs once)

### 🩵 Feature structs

$\color{#17A99A}\texttt{VkPhysicalDeviceVulkan12Features}$: Lists the Vulkan 1.2 features our GPU must support.
$\color{#8E6FD8}\textsf{Key fields:}$ `bufferDeviceAddress`, `descriptorIndexing`.

$\color{#17A99A}\texttt{VkPhysicalDeviceVulkan13Features}$: Lists the Vulkan 1.3 features our GPU must support.
$\color{#8E6FD8}\textsf{Key fields:}$ `dynamicRendering` (draw without render passes), `synchronization2` (the new barrier and submit structs).

### 🩵 Command pool and buffer

$\color{#17A99A}\texttt{VkCommandPoolCreateInfo}$: Describes the pool that command buffers come from.
$\color{#8E6FD8}\textsf{Key fields:}$ `queueFamilyIndex`, `flags` (`RESET_COMMAND_BUFFER_BIT`: we can reset each buffer).

$\color{#17A99A}\texttt{VkCommandBufferAllocateInfo}$: Says how many command buffers we take from the pool.
$\color{#8E6FD8}\textsf{Key fields:}$ `commandPool`, `level` (`PRIMARY`: can go straight to the queue), `commandBufferCount`.

### 🩵 Sync objects

$\color{#17A99A}\texttt{VkFenceCreateInfo}$: Creates a fence. A fence tells the CPU "the GPU is done".
$\color{#8E6FD8}\textsf{Key field:}$ `flags` (`SIGNALED_BIT`: start signaled, so the first frame does not wait forever).

$\color{#17A99A}\texttt{VkSemaphoreCreateInfo}$: Creates a semaphore. A semaphore tells one GPU job "the other job is done".
$\color{#8E6FD8}\textsf{Key fields:}$ none, only `sType`.

---

## 🟣 2. Every frame (inside the loop)

### 🩵 Start recording

$\color{#17A99A}\texttt{VkCommandBufferBeginInfo}$: Says how we will use the command buffer.
$\color{#8E6FD8}\textsf{Key fields:}$ `flags` (`ONE_TIME_SUBMIT_BIT`: we send it once, then record again next frame).

### 🩵 Layout change (barrier)

$\color{#17A99A}\texttt{VkImageMemoryBarrier2}$: Changes the layout of an image and sets the order of work.
$\color{#8E6FD8}\textsf{Key fields:}$ `image`, `oldLayout`, `newLayout`, `srcStageMask`, `srcAccessMask`, `dstStageMask`, `dstAccessMask`, `subresourceRange`.
Used twice per frame: before drawing and before presenting.

$\color{#17A99A}\texttt{VkDependencyInfo}$: Puts barriers in one package for `vkCmdPipelineBarrier2`.
$\color{#8E6FD8}\textsf{Key fields:}$ `imageMemoryBarrierCount`, `pImageMemoryBarriers`.

### 🩵 Dynamic rendering (drawing)

$\color{#17A99A}\texttt{VkRenderingAttachmentInfo}$: Describes one image we draw into.
$\color{#8E6FD8}\textsf{Key fields:}$ `imageView`, `imageLayout`, `loadOp` (`CLEAR`: clear at the start), `storeOp` (`STORE`: keep the result), `clearValue`.

$\color{#17A99A}\texttt{VkRenderingInfo}$: The main settings of one drawing job.
$\color{#8E6FD8}\textsf{Key fields:}$ `renderArea`, `layerCount`, `colorAttachmentCount`, `pColorAttachments`.

### 🩵 Submit

$\color{#17A99A}\texttt{VkCommandBufferSubmitInfo}$: Points to the command buffer we send to the GPU.
$\color{#8E6FD8}\textsf{Key field:}$ `commandBuffer`.

$\color{#17A99A}\texttt{VkSemaphoreSubmitInfo}$: Says which semaphore to wait for or signal, and at which stage.
$\color{#8E6FD8}\textsf{Key fields:}$ `semaphore`, `stageMask`.

$\color{#17A99A}\texttt{VkSubmitInfo2}$: The whole submit: what to wait for, what to run, what to signal.
$\color{#8E6FD8}\textsf{Key fields:}$ `pWaitSemaphoreInfos`, `pCommandBufferInfos`, `pSignalSemaphoreInfos` (each has a count field).

### 🩵 Present

$\color{#17A99A}\texttt{VkPresentInfoKHR}$: Shows the finished image on the screen.
$\color{#8E6FD8}\textsf{Key fields:}$ `pWaitSemaphores`, `pSwapchains`, `pImageIndices`.

---

## 🟣 3. Small nested structs

$\color{#17A99A}\texttt{VkImageSubresourceRange}$: Says which part of an image we touch. For us it is always the whole color image.
$\color{#8E6FD8}\textsf{Fields:}$ `aspectMask`, `baseMipLevel`, `levelCount`, `baseArrayLayer`, `layerCount`.

$\color{#17A99A}\texttt{VkClearValue}$: The color used to clear. `color.float32[0..3]` means red, green, blue, alpha.

$\color{#17A99A}\texttt{VkRect2D}$ and $\color{#17A99A}\texttt{VkExtent2D}$: The drawing area. `VkExtent2D` is width and height. `VkRect2D` adds a start point (`offset`).

---

## 🩵 Words to remember

- $\color{#8E6FD8}\textsf{Layout:}$ How an image is arranged in GPU memory for one job.
- $\color{#8E6FD8}\textsf{Barrier:}$ A command that changes the layout and sets the order of work.
- $\color{#8E6FD8}\textsf{Semaphore:}$ A signal between two GPU jobs.
- $\color{#8E6FD8}\textsf{Fence:}$ A signal from the GPU to the CPU.
- $\color{#8E6FD8}\textsf{Image / image view:}$ The image itself / a way to look at it. A barrier needs `image`, drawing needs `imageView`.
- $\color{#8E6FD8}\textsf{Attachment:}$ An image we draw into.

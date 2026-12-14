declare global {
  interface Window {
    webkit: {
      messageHandlers: {
        singularity: {
          postMessage(name: string): Promise<number>
        }
      }
    }
  }
}

export function getParameter(name: string): Promise<number> {
  return window.webkit.messageHandlers.singularity.postMessage(name)
}
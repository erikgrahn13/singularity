import { useState, useEffect } from 'react'
import heroImg from './assets/hero.png'
import reactLogo from './assets/react.svg'
import viteLogo from './assets/vite.svg'
import './App.css'

function App() {
  const [count, setCount] = useState(0)

  const gain = getParameter('Volume');
  const [parameter, setParameter] = useState(() => ({
    value: gain.getValue(),
    min: gain.min,
    max: gain.max,
  }));
  // console.log(gain);
  useEffect(() => gain.subscribe(value => {
    setParameter({
      value,
      min: gain.min,
      max: gain.max,
    });
  }), [gain]);
  // const gain = useParameter('Volume');
  // const gain = await getParameter('Volume');
  // window.webkit.messageHandlers.singularity.postMessage({
  //   id: 13,
  //   value: 0.75
  // });

  // console.log("erik: ", gain);
  return (
    <>
      <section id="center">
        <div className="hero">
          <img src={heroImg} className="base" width="170" height="179" alt="" />
          <img src={reactLogo} className="framework" alt="React logo" />
          <img src={viteLogo} className="vite" alt="Vite logo" />
        </div>
        <div>
          <h1>Get started Erik</h1>
          <p>
            Edit <code>src/App.tsx</code> and save to test <code>HMR</code>
          </p>
        </div>
        <button
          type="button"
          className="counter"
          onClick={() => setCount((count) => count + 1)}
        >
          Count is {count}
        </button>
        <input
          type="range"
          min={parameter.min}
          max={parameter.max}
          step={0.1}
          value={parameter.value ?? 0}
            onPointerDown={() => gain.beginGesture()}
            onChange={event => {
              gain.setValue(event.currentTarget.valueAsNumber);
            }}
            onPointerUp={() => gain.endGesture()}
            onPointerCancel={() => gain.endGesture()}
        />

        {/* <input
          type="range"
          min={-10}
          max={10}
          step={0.1}
          defaultValue={0}
          onChange={(event) => {
            window.webkit?.messageHandlers?.singularity?.postMessage({
              type: 'setValue',
              id: 13,
              value: event.currentTarget.valueAsNumber,
            });
          }}
        /> */}
            {/* <input
      type="range"
      min={gain.minValue}
      max={gain.maxValue}
      step={0.1}
      value={gain.value}
      onChange={event => {
        gain.setValue(event.currentTarget.valueAsNumber);
      }}
    /> */}
      </section>

      <div className="ticks"></div>

      <section id="next-steps">
        <div id="docs">
          <svg className="icon" role="presentation" aria-hidden="true">
            <use href="/icons.svg#documentation-icon"></use>
          </svg>
          <h2>Documentation</h2>
          <p>Your questions, answered</p>
          <ul>
            <li>
              <a href="https://vite.dev/" target="_blank">
                <img className="logo" src={viteLogo} alt="" />
                Explore Vite
              </a>
            </li>
            <li>
              <a href="https://react.dev/" target="_blank">
                <img className="button-icon" src={reactLogo} alt="" />
                Learn more
              </a>
            </li>
          </ul>
        </div>
        <div id="social">
          <svg className="icon" role="presentation" aria-hidden="true">
            <use href="/icons.svg#social-icon"></use>
          </svg>
          <h2>Connect with us</h2>
          <p>Join the Vite community</p>
          <ul>
            <li>
              <a href="https://github.com/vitejs/vite" target="_blank">
                <svg
                  className="button-icon"
                  role="presentation"
                  aria-hidden="true"
                >
                  <use href="/icons.svg#github-icon"></use>
                </svg>
                GitHub
              </a>
            </li>
            <li>
              <a href="https://chat.vite.dev/" target="_blank">
                <svg
                  className="button-icon"
                  role="presentation"
                  aria-hidden="true"
                >
                  <use href="/icons.svg#discord-icon"></use>
                </svg>
                Discord
              </a>
            </li>
            <li>
              <a href="https://x.com/vite_js" target="_blank">
                <svg
                  className="button-icon"
                  role="presentation"
                  aria-hidden="true"
                >
                  <use href="/icons.svg#x-icon"></use>
                </svg>
                X.com
              </a>
            </li>
            <li>
              <a href="https://bsky.app/profile/vite.dev" target="_blank">
                <svg
                  className="button-icon"
                  role="presentation"
                  aria-hidden="true"
                >
                  <use href="/icons.svg#bluesky-icon"></use>
                </svg>
                Bluesky
              </a>
            </li>
          </ul>
        </div>
      </section>

      <div className="ticks"></div>
      <section id="spacer"></section>
    </>
  )
}

export default App

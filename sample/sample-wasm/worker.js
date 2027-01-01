// Appended to the output of Emscripten, runs in several web workers.
Module.onRuntimeInitialized = () => {
    const evaluate = Module._Evaluate, setFormula = Module.cwrap('SetFormula', 'number', ['string', 'number']);
    let z = 0, id = 0, numPoints = 0;

    const set = (formula, engine) => {
        const error = setFormula(formula, engine);
        return error ? UTF8ToString(error) : '';
    };

    // Nanoseconds for one evaluation, the best of several attempts
    const measure = formula => {
        return [3000, 100000, 200000].map((count, engine) => {
            count = Math.min(count, numPoints);
            set(formula, engine);
            let best = Infinity;
            for (let i = 0; i < 4; ++i) {
                const start = performance.now();
                evaluate(count, 0.5, 0, 0);
                best = Math.min(best, (performance.now() - start) * 1e6 / count);
            }
            return best;
        });
    };

    onmessage = ({data}) => {
        if (data.type === 'init') {
            const x = Module._CreatePoints(data.num, data.first, data.step, data.radius) >> 2, y = Module._GetY() >> 2;
            z = Module._GetZ() >> 2;
            numPoints = data.num;
            const points = new Float32Array(2 * data.num);
            for (let i = 0; i < data.num; ++i) {
                points[2 * i] = HEAPF32[x + i];
                points[2 * i + 1] = HEAPF32[y + i];
            }
            postMessage({type: 'points', points}, [points.buffer]);
        } else if (data.type === 'formula') {
            const error = set(data.formula, data.engine);
            if (!error) id = data.id;
            const times = !error && data.measure ? measure(data.formula) : null;
            if (times) set(data.formula, data.engine);
            postMessage({type: 'formula', id: data.id, error, times});
        } else {
            const start = performance.now();
            const valid = evaluate(data.num, data.t, data.mx, data.my);
            const ms = performance.now() - start;
            const heights = HEAPF32.slice(z, z + data.num);
            postMessage({type: 'frame', id, valid, ms, heights}, [heights.buffer]);
        }
    };

    postMessage({type: 'ready'});
};

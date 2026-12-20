window.NQ = window.NQ || {};

NQ.internal = {
    version() {
        return window.nq.get_version();
    },

    greeting(name, age) {
        return window.nq.greet(name, age);
    }
};
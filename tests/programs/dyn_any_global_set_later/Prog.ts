class Settings {
    volume = 5;

    louder(): number {
        this.volume = this.volume + 1;
        return this.volume;
    }
}

let current: any = null;

function volume(): string {
    return current === null ? "unset" : "volume " + current.volume;
}

function init(): void {
    if (current === null) {
        current = new Settings();
    }
}

export function run(): void {
    console.log(volume());
    init();
    console.log(volume());
    current.louder();
    init();
    console.log(current.louder());
    console.log(volume());
}

class Grid {
    width = 4;
    height = 3;
    cells = this.width * this.height;
    label = "grid " + this.width + "x" + this.height;
    visits = 0;

    constructor(scale: number) {
        this.width = this.width * scale;
        this.visits = this.cells;
    }

    describe(): string {
        return this.label + " now " + this.width + "x" + this.height + ", cells " + this.cells + ", visits " + this.visits;
    }
}

export function run(): void {
    console.log(new Grid(1).describe());
    console.log(new Grid(3).describe());
    const g = new Grid(2);
    g.cells = g.width * g.height;
    console.log(g.describe());
}

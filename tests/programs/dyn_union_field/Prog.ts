class Cell {
    content: any = 0;

    put(value: any): void {
        this.content = value;
    }

    show(): string {
        return "<" + this.content + ">";
    }
}

export function run(): void {
    const cell = new Cell();
    console.log(cell.show());
    cell.put("text");
    console.log(cell.show());
    cell.put(42);
    console.log(cell.show());
}

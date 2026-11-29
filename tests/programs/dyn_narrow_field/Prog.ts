class Box {
    content: any = 4;

    describe(): string {
        if (typeof this.content === "number") {
            return "holds " + (this.content * 2);
        }
        return "holds something else";
    }
}

export function run(): void {
    const box = new Box();
    console.log(box.describe());
    box.content = false;
    console.log(box.describe());
}

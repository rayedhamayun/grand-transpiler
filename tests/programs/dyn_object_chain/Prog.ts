class Builder {
    text: string = "";

    add(part: string): Builder {
        this.text = this.text + part;
        return this;
    }
}

export function run(): void {
    const b: any = new Builder();
    const same: any = b.add("a").add("b");
    same.add("c");
    console.log(b.text);
}

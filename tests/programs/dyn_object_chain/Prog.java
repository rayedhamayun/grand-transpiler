class Builder {
    String text = "";

    Builder add(String part) {
        text = text + part;
        return this;
    }
}

public class Prog {
    public static void run() {
        Builder b = new Builder();
        Builder same = b.add("a").add("b");
        same.add("c");
        System.out.println(b.text);
    }
}

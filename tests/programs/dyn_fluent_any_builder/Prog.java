class Sentence {
    String text = "";
    int words = 0;

    Sentence add(String w) {
        text = text + (text.equals("") ? "" : " ") + w;
        words++;
        return this;
    }
}

public class Prog {
    static Object build(Object start) {
        return ((Sentence) start).add("hello").add("world");
    }

    public static void run() {
        Object s = new Sentence();
        Object r = build(s);
        System.out.println(((Sentence) r).text);
        System.out.println(((Sentence) build(r)).text);
        System.out.println(((Sentence) r).add("again").words);
    }
}

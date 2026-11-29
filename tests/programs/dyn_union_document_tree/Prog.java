class Element {
    String tag;
    Object first;
    Object second;

    Element(String tag, Object first, Object second) {
        this.tag = tag;
        this.first = first;
        this.second = second;
    }
}

public class Prog {
    static String render(Object n) {
        if (n == null) {
            return "";
        }
        if (n instanceof String) {
            return (String) n;
        }
        Element e = (Element) n;
        return "<" + e.tag + ">" + render(e.first) + render(e.second) + "</" + e.tag + ">";
    }

    static int textLength(Object n) {
        if (n == null) {
            return 0;
        }
        if (n instanceof String) {
            return ((String) n).length();
        }
        return textLength(((Element) n).first) + textLength(((Element) n).second);
    }

    public static void run() {
        Element doc = new Element("p", "hi ", new Element("b", "there", null));
        System.out.println(render(doc));
        System.out.println(textLength(doc));
        ((Element) doc.second).second = new Element("i", "!", "?");
        System.out.println(render(doc));
        System.out.println(textLength(doc.second));
    }
}

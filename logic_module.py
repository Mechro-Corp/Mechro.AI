import sys
import json
import re

def normalize_text(text):
    """Normalize industry jargon and technician shorthand."""
    text = text.lower()
    
    # Machine Models
    text = re.sub(r'tracstar', 'TracStar', text, flags=re.I)
    text = re.sub(r'acrobat', 'Acrobat', text, flags=re.I)
    text = re.sub(r'pitbull', 'PitBull', text, flags=re.I)
    
    # Common Terms
    text = re.sub(r'pressure dropping|loss of pressure', 'pressure_loss', text)
    text = re.sub(r'leaking|leakage', 'leak', text)
    text = re.sub(r'hot|cold|temperature|temp', 'temp_variance', text)
    text = re.sub(r'trimming|shaving', 'trimmer_operation', text)
    
    return text

def main():
    if len(sys.argv) < 2:
        print(json.dumps({"error": "No input provided"}))
        return

    input_text = sys.argv[1]
    
    # 1. Perception Step (Normalization)
    normalized = normalize_text(input_text)
    
    # 2. Heuristic Analysis (Confidence)
    confidence = 0.5
    if "TracStar" in normalized or "Acrobat" in normalized:
        confidence += 0.2
    if "pressure" in normalized or "temp" in normalized:
        confidence += 0.2

    # 3. Formulate perception output
    perception = {
        "original": input_text,
        "normalized": normalized,
        "confidence": min(confidence, 1.0),
        "module": "Python Logic Analyst",
        "keywords": [w for w in ["pressure", "leak", "temp", "trimmer", "bead"] if w in normalized]
    }
    
    print(json.dumps(perception))

if __name__ == "__main__":
    main()
